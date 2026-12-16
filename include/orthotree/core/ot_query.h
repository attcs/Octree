/*
MIT License

Copyright (c) 2021 Attila Csikós

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#pragma once

#include "../core/types.h"
#include "../detail/partitioning.h"
#include "../detail/sequence_view.h"
#include "../detail/utils.h"
#include "../detail/zip_view.h"
#include "configuration.h"
#include "entity_adapter.h"
#include "ot_base.h"


#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <concepts>
#include <functional>
#include <iterator>
#include <limits>
#include <map>
#include <numeric>
#include <optional>
#include <queue>
#include <span>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>


namespace OrthoTree
{

  // TraverseControl is the result type of node-visitor functions' procedure.
  enum class TraverseControl
  {
    Terminate,    // Terminates the traverse
    SkipChildren, // Skips children nodes
    Continue      // Continues the traverse
  };

  // OrthoTree: Non-owning Base container which spatially organize data ids in N dimension space into a hash-table by Morton Z order.
  template<typename T>
  concept OrthoTreeCoreView = requires(
    const T ct,
    typename T::NodeIDCR nodeID,
    typename T::NodeValue nodeValue,
    typename T::EA::Geometry const& geometry,
    typename T::EA::EntityContainerView entities,
    typename T::EntityID entityID) {
    typename T::NodeID;
    typename T::NodeIDCR;
    typename T::NodeValue;
    typename T::EA;
    typename T::GA;
    typename T::CONFIG;
    typename T::FloatGA;

    { T::GetRootNodeID() } -> std::convertible_to<typename T::NodeID>;
    { ct.GetRootNodeValue() } -> std::convertible_to<typename T::NodeValue>;
    { ct.GetNodeValue(nodeID) } -> std::convertible_to<typename T::NodeValue>;

    { ct.GetNodeChildren(nodeValue) };
    { ct.GetNodeEntities(nodeValue) };

    { ct.GetNodeBox(nodeValue) };
    { ct.GetNodeMinPoint(nodeValue) };
    { ct.GetNodeSize(nodeValue) };
    { ct.AreChildNodesOverlapping() } -> std::convertible_to<bool>;

    { ct.IsNodeEntitiesEmpty(nodeValue) } -> std::convertible_to<bool>;

    { ct.GetNodeCount() } -> std::convertible_to<std::size_t>;
  };

  template<typename TOrthoTreeCore>
  class OrthoTreeQueryBase : public TOrthoTreeCore
  {
  public:
    using Core = TOrthoTreeCore;
    ORTHOTREE_DEPENDENT_TYPES(Core);

  public:
#ifdef ORTHOTREE__PUBLIC_NODE_INTERFACE
    static_assert(OrthoTreeCoreView<TOrthoTreeCore>);
#endif
    static_assert(GeometryAdapterConcept<GA, GA::DIMENSION_NO, TVector, TBox, TRay, TPlane, TScalar, TFloatScalar>);
    static_assert(0 < GA::DIMENSION_NO && GA::DIMENSION_NO < 64);

    static_assert(std::is_trivially_copyable_v<EntityID>, "Only trivially copyable EntityID types are supported!");
    static_assert(CONFIG::IS_HOMOGENEOUS_GEOMETRY, "Mixed geometry types are not supported yet!");
    static_assert(EA::GEOMETRY_TYPE == GeometryType::Point || EA::GEOMETRY_TYPE == GeometryType::Box, "Entity geometry type is not supported!");

    using TOrthoTreeCore::TOrthoTreeCore;

    using NodeID = typename Core::NodeID;
    using NodeIDCR = typename Core::NodeIDCR;
    using NodeValue = Core::NodeValue;

  protected: // Aid struct to partitioning and distance ordering
    template<typename T>
    using DimArray = std::array<T, GA::DIMENSION_NO>;

  public:
    // Insert entity into the tree, if there is no entity within the same location by tolerance.
    bool InsertUnique(
      EA::Geometry const& entityGeometry,
      EntityContainerView entities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      InsertionMode insertionMode = InsertionMode::Balanced) noexcept
      requires(EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed)
    {
      if (Core::Contains(entityGeometry, entities, tolerance))
        return false;

      auto const entityID = EntityID(EA::GetEntityCount(entities));
      return insertionMode == InsertionMode::Balanced ? Core::Insert(entityID, entityGeometry, entities)
                                                      : Core::InsertIntoLeaf(entityID, entityGeometry, insertionMode);
    }

    // Insert entity into the tree, if there is no entity within the same location by tolerance.
    bool InsertUnique(
      EntityID entityID,
      EA::Geometry const& entityGeometry,
      EntityContainerView entities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      InsertionMode insertionMode = InsertionMode::Balanced) noexcept
      requires(EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
    {
      if (Core::Contains(entityGeometry, entities, tolerance))
        return false;

      return insertionMode == InsertionMode::Balanced ? Core::Insert(entityID, entityGeometry, entities)
                                                      : Core::InsertIntoLeaf(entityID, entityGeometry, insertionMode);
    }


  public:
    constexpr TBox GetNodeBox(NodeValue nodeValue) const noexcept
    {
      return detail::ConvertBox<GA, FloatGA>(Core::GetNodeBox(nodeValue));
    }


    // Node interface
#ifdef ORTHOTREE__PUBLIC_NODE_INTERFACE
  public:
#else
  protected:
#endif

    // Visit nodes in breadth first order
    constexpr void TraverseNodesBreadthFirst(auto&& procedure, NodeValue rootNodeValue) const noexcept
    {
      if (Core::GetNodeCount() == 0)
        return;

      auto queue = std::queue<NodeValue>();
      queue.push(rootNodeValue);
      while (!queue.empty())
      {
        auto const nodeValue = queue.front();
        queue.pop();

        auto const traverseControl = procedure(nodeValue);
        switch (traverseControl)
        {
        case TraverseControl::Terminate: return;
        case TraverseControl::SkipChildren: continue;
        case TraverseControl::Continue:
          for (NodeIDCR childNodeID : Core::GetNodeChildren(nodeValue))
            queue.push(Core::GetNodeValue(childNodeID));

          break;
        }
      }
    }

    // Visit nodes in depth first order
    constexpr void TraverseNodesDepthFirst(auto&& procedure, NodeValue pRootValue) const noexcept
    {
      if (Core::GetNodeCount() == 0)
        return;

      auto nodeStack = std::vector<NodeValue>{};
      nodeStack.reserve(64);
      nodeStack.push_back(pRootValue);

      while (!nodeStack.empty())
      {
        auto const currentNodeValue = nodeStack.back();
        nodeStack.pop_back();

        auto const control = procedure(currentNodeValue);
        switch (control)
        {
        case TraverseControl::Terminate: return;
        case TraverseControl::SkipChildren: continue;
        case TraverseControl::Continue: {
          for (auto const& childNodeID : Core::GetNodeChildren(currentNodeValue))
          {
            nodeStack.push_back(Core::GetNodeValue(childNodeID));
          }
          break;
        }
        }
      }
    }

    // Visit nodes in priority order
    constexpr void TraverseNodesByPriority(auto&& procedure, auto&& priorityCalculator, NodeValue rootNodeValue) const noexcept
    {
      if (Core::GetNodeCount() == 0)
        return;

      using TPriorityResult = std::invoke_result_t<decltype(priorityCalculator), NodeValue>;
      using TPriority = typename detail::IsStdOptional<TPriorityResult>::BaseType;

      auto constexpr GetValue = [](auto const& pr) noexcept -> TPriority {
        if constexpr (detail::IsStdOptionalV<TPriorityResult>)
          return *pr;
        else
          return pr;
      };

      struct PrioritizedNode
      {
        NodeValue nodeValue;
        TPriority priority;

        constexpr auto operator<=>(PrioritizedNode const& other) const noexcept { return priority <=> other.priority; }
      };

      auto nodePriority = priorityCalculator(rootNodeValue);
      if constexpr (detail::IsStdOptionalV<TPriorityResult>)
      {
        if (!nodePriority)
          return;
      }

      auto nodesToProceed = std::priority_queue<PrioritizedNode, std::vector<PrioritizedNode>, std::greater<PrioritizedNode>>();
      nodesToProceed.push({ rootNodeValue, GetValue(nodePriority) });
      while (!nodesToProceed.empty())
      {
        auto const [nodeValue, priority] = nodesToProceed.top();
        nodesToProceed.pop();

        auto const control = procedure(nodeValue, priority);
        switch (control)
        {
        case TraverseControl::Terminate: return;
        case TraverseControl::SkipChildren: continue;
        case TraverseControl::Continue: break;
        }

        for (NodeIDCR childNodeID : Core::GetNodeChildren(nodeValue))
        {
          auto const& childNodeValue = Core::GetNodeValue(childNodeID);
          auto childNodePriority = priorityCalculator(childNodeValue);

          if constexpr (detail::IsStdOptionalV<TPriorityResult>)
          {
            if (!childNodePriority)
              continue;
          }

          nodesToProceed.push({ childNodeValue, GetValue(childNodePriority) });
        }
      }
    }

    // Visit nodes in breadth first order (procedure requires node interface)
    constexpr void TraverseNodesBreadthFirst(auto&& procedure) const noexcept
    {
      if (Core::GetNodeCount() == 0)
        return;

      TraverseNodesBreadthFirst(std::forward<decltype(procedure)>(procedure), Core::GetRootNodeValue());
    }

    // Visit nodes in depth first order (procedure requires node interface)
    constexpr void TraverseNodesDepthFirst(auto&& procedure) const noexcept
    {
      if (Core::GetNodeCount() == 0)
        return;

      TraverseNodesDepthFirst(std::forward<decltype(procedure)>(procedure), Core::GetRootNodeValue());
    }

    // Visit nodes in priority order (procedure and priorityCalculator require node interface)
    constexpr void TraverseNodesByPriority(auto&& procedure, auto&& priorityCalculator) const noexcept
    {
      if (Core::GetNodeCount() == 0)
        return;

      TraverseNodesByPriority(
        std::forward<decltype(procedure)>(procedure), std::forward<decltype(priorityCalculator)>(priorityCalculator), Core::GetRootNodeValue());
    }

  public:
    // Visit entities in breadth first order
    // Accepted procedure signature: TraverseControl(auto const& entitiesInNode, TBox const& nodeBox). Where entitiesInNode is iterable of EntityID.
    constexpr void TraverseEntitiesBreadthFirst(auto&& procedure) const noexcept
    {
      TraverseNodesBreadthFirst([&, this](auto const nodeValue) { return procedure(Core::GetNodeEntities(nodeValue), GetNodeBox(nodeValue)); });
    }

    // Visit entities in depth first order
    // Accepted procedure signature: TraverseControl(auto const& entitiesInNode, TBox const& nodeBox). Where entitiesInNode is iterable of EntityID.
    constexpr void TraverseEntitiesDepthFirst(auto&& procedure) const noexcept
    {
      TraverseNodesDepthFirst([&, this](auto const nodeValue) { return procedure(Core::GetNodeEntities(nodeValue), GetNodeBox(nodeValue)); });
    }

    // Visit entities in priority order
    // Accepted procedure signature: TraverseControl(auto const& entitiesInNode, TBox const& nodeBox, TPriorityValue priority). Where entitiesInNode
    // is iterable of EntityID. Accepted priorityCalculator signature: TPriority(TBox const& nodeBox).
    //   Where TPriority is TPriorityValue or std::optional<TPriorityValue>. TPriorityValue is any type that is comparable by operator<. If it is
    //   wrapped in std::optional, nodes with std::nullopt priority will be skipped.
    constexpr void TraverseEntitiesByPriority(auto&& procedure, auto&& priorityCalculator) const noexcept
    {
      TraverseNodesByPriority(
        [&, this](auto const nodeValue, auto const& priority) {
          return procedure(Core::GetNodeEntities(nodeValue), GetNodeBox(nodeValue), priority);
        },
        [&, this](auto const nodeValue) { return priorityCalculator(GetNodeBox(nodeValue)); });
    }

    // Collect all item id, traversing the tree in breadth-first search order
    std::vector<EntityID> GetEntitiesBreadthFirst(NodeIDCR rootNodeID = Core::GetRootNodeID(), bool shouldSortInsideNodes = false) const noexcept
    {
      auto entityIDs = std::vector<EntityID>();
      if (Core::GetNodeCount() == 0)
        return entityIDs;

      TraverseNodesBreadthFirst(
        [&, this](auto const nodeValue) {
          auto const& entities = Core::GetNodeEntities(nodeValue);
          auto const entityIDsSize = entityIDs.size();
          entityIDs.insert(entityIDs.end(), entities.begin(), entities.end());
          if (shouldSortInsideNodes)
            std::sort(entityIDs.begin() + entityIDsSize, entityIDs.end());

          return TraverseControl::Continue;
        },
        Core::GetNodeValue(rootNodeID));
      return entityIDs;
    }

  private:
    void CollectAllEntitiesInDFSRecursive(NodeValue parentNode, std::vector<EntityID>& foundEntities, bool shouldSortInsideNodes) const noexcept
    {
      auto const& entities = Core::GetNodeEntities(parentNode);
      auto const entityIDsSize = foundEntities.size();
      foundEntities.insert(foundEntities.end(), entities.begin(), entities.end());
      if (shouldSortInsideNodes)
        std::sort(foundEntities.begin() + entityIDsSize, foundEntities.end());

      for (NodeIDCR childKey : Core::GetNodeChildren(parentNode))
        CollectAllEntitiesInDFSRecursive(Core::GetNodeValue(childKey), foundEntities, shouldSortInsideNodes);
    }

  public:
    // Collect all entity id, traversing the tree in depth-first search pre-order
    std::vector<EntityID> GetEntitiesDepthFirst(NodeID parentKey = Core::GetRootNodeID(), bool shouldSortInsideNodes = false) const noexcept
    {
      auto entityIDs = std::vector<EntityID>{};
      if (Core::GetNodeCount() == 0)
        return entityIDs;

      CollectAllEntitiesInDFSRecursive(Core::GetNodeValue(parentKey), entityIDs, shouldSortInsideNodes);
      return entityIDs;
    }


    template<typename TTester, typename... TAgainst>
    static constexpr auto TestEntity(TTester const& tester, EntityID entityID, EntityContainerView entities, [[maybe_unused]] TAgainst&&... against) noexcept
    {
      if constexpr (std::is_same_v<TTester, std::monostate>)
      {
        return true;
      }
      else if constexpr (sizeof...(against) > 0 && std::is_invocable_v<TTester, EntityID, TAgainst...>)
      {
        return tester(entityID, std::forward<TAgainst>(against)...);
      }
      else if constexpr (sizeof...(against) > 0 && std::is_invocable_v<TTester, typename EA::Entity, TAgainst...>)
      {
        return tester(EA::GetEntity(entities, entityID), std::forward<TAgainst>(against)...);
      }
      else if constexpr (sizeof...(against) == 1 && std::is_invocable_v<TTester, TAgainst..., EntityID>)
      {
        return tester(std::forward<TAgainst>(against)..., entityID);
      }
      else if constexpr (sizeof...(against) == 1 && std::is_invocable_v<TTester, TAgainst..., typename EA::Entity>)
      {
        return tester(std::forward<TAgainst>(against)..., EA::GetEntity(entities, entityID));
      }
      else if constexpr (std::is_invocable_v<TTester, EntityID>)
      {
        return tester(entityID);
      }
      else if constexpr (std::is_invocable_v<TTester, typename EA::Entity>)
      {
        return tester(EA::GetEntity(entities, entityID));
      }
      else
      {
        static_assert(sizeof(TTester) == 0, "Unsupported tester signature");
      }
    }

  public: // Search functions
    // Pick search
    //
    // Accepted tester signatures:
    // * bool(EntityID) / bool(EntityID, TVector&)
    // * bool(Entity) / bool(Entity, TVector&)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PickSearch(
      TVector const& pickPoint, EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const noexcept
    {
      auto foundEntityIDs = std::vector<EntityID>();
      if (Core::GetNodeCount() == 0)
        return foundEntityIDs;

      auto const& pickPointF = detail::ConvertPoint<FloatGA, GA>(pickPoint);
      auto const rootNodeValue = Core::GetRootNodeValue();
      if (!FloatGA::DoesBoxContainPoint(Core::GetNodeMinPoint(rootNodeValue), Core::GetNodeSize(rootNodeValue), pickPointF, tolerance))
        return foundEntityIDs;

      foundEntityIDs.reserve(100);

      TraverseNodesDepthFirst([&, this](auto const nodeValue) {
        if (!FloatGA::DoesBoxContainPoint(Core::GetNodeMinPoint(nodeValue), Core::GetNodeSize(nodeValue), pickPointF, tolerance))
          return TraverseControl::SkipChildren;

        auto const pointTest = [&, this](auto const entityID) {
          if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
          {
            return GA::ArePointsEqual(EA::GetGeometry(entities, entityID), pickPoint, tolerance);
          }
          else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
          {
            return GA::DoesBoxContainPoint(EA::GetGeometry(entities, entityID), pickPoint, tolerance);
          }
          else
          {
            static_assert(false, "Unsupported geometry type!");
          }
          ORTHOTREE_UNREACHABLE();
        };

        std::ranges::copy_if(Core::GetNodeEntities(nodeValue), std::back_inserter(foundEntityIDs), [&, this](auto const entityID) {
          if (!pointTest(entityID))
            return false;

          return TestEntity(tester, entityID, entities, pickPoint);
        });

        return TraverseControl::Continue;
      });

      return foundEntityIDs;
    }

  public:
    // Range search
    //
    // Accepted tester signatures:
    // * bool(EntityID)
    // * bool(EntityID, TVector&)
    // * bool(Entity)
    // * bool(Entity, TVector&)
    template<typename TTester = std::monostate>
    std::vector<EntityID> RangeSearch(
      TBox const& range,
      EntityContainerView entities,
      RangeSearchMode rangeSearchMode = RangeSearchMode::Inside,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TTester&& tester = {}) const noexcept
    {
      auto foundEntities = std::vector<EntityID>{};
      if (Core::GetNodeCount() == 0)
        return foundEntities;

      auto const& rangeF = detail::ConvertBox<FloatGA, GA>(range);

      // If the range is degenerate/inverted on any axis, return empty to remain consistent across all node geometries.
      bool isDegenerateRange = false;
      detail::static_for<GA::DIMENSION_NO>([&](auto dimensionID) noexcept {
        if (!(FloatGA::GetBoxMinC(rangeF, dimensionID) < FloatGA::GetBoxMaxC(rangeF, dimensionID)))
          isDegenerateRange = true;
      });
      if (isDegenerateRange)
        return foundEntities;

      auto const boxTest = [&, this](auto const entityID) {
        if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
        {
          return GA::DoesBoxContainPoint(range, EA::GetGeometry(entities, entityID), tolerance);
        }
        else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
        {
          switch (rangeSearchMode)
          {
          case RangeSearchMode::Overlap: return GA::AreBoxesOverlappedStrict(range, EA::GetGeometry(entities, entityID), tolerance);
          case RangeSearchMode::Inside: return GA::AreBoxesOverlapped(range, EA::GetGeometry(entities, entityID), true, false, tolerance);
          }
        }
        else
        {
          static_assert(false, "Unsupported geometry type!");
        }
        ORTHOTREE_UNREACHABLE();
      };

      auto const& searchRangeMinPoint = FloatGA::GetBoxMinPoint(rangeF);
      auto const searchRangeSize = FloatGA::GetBoxSize(rangeF);
      auto const nodeOverlapTolerance =
        (EA::GEOMETRY_TYPE == GeometryType::Box && rangeSearchMode == RangeSearchMode::Overlap) ? -tolerance : tolerance;

      // Performance note: check root overlap/containment before DFS to avoid heap-allocating the traversal stack
      // on misses and to fast-path full-tree hits (direct GetEntityStorage copy on static cores, std::iota on
      // ContiguousIndex dynamic cores without a custom tester, or flat m_nodes scan otherwise). Removing this
      // fast path regresses full-world RangeSearch by >10x at N = 100k.
      auto const rootNodeValue = Core::GetRootNodeValue();
      auto const& rootMinPoint = Core::GetNodeMinPoint(rootNodeValue);
      auto const& rootSize = Core::GetNodeSize(rootNodeValue);
      if (!FloatGA::AreBoxesOverlappingByMinPoint(searchRangeMinPoint, searchRangeSize, rootMinPoint, rootSize, nodeOverlapTolerance))
        return foundEntities;

      if (FloatGA::DoesBoxContainBox(rangeF, rootMinPoint, rootSize, nodeOverlapTolerance))
      {
        if constexpr (requires(OrthoTreeQueryBase const& self) { self.Core::GetEntityStorage(); })
        {
          auto const& allEntities = Core::GetEntityStorage();
          if constexpr (std::is_same_v<TTester, std::monostate>)
          {
            foundEntities.assign(allEntities.begin(), allEntities.end());
          }
          else
          {
            foundEntities.reserve(allEntities.size());
            std::ranges::copy_if(allEntities, std::back_inserter(foundEntities), [&, this](auto const entityID) {
              return TestEntity(tester, entityID, entities, range);
            });
          }
          return foundEntities;
        }
        else if constexpr (requires(OrthoTreeQueryBase const& self) { self.Core::GetNodes(); })
        {
          auto const entityCount = EA::GetEntityCount(entities);
          if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::ContiguousIndex && std::is_same_v<TTester, std::monostate>)
          {
            foundEntities.resize(entityCount);
            std::iota(foundEntities.begin(), foundEntities.end(), EntityID{});
            return foundEntities;
          }
          else
          {
            foundEntities.reserve(entityCount);
            for (auto const& [nodeID, node] : Core::GetNodes())
            {
              auto const& nodeEntities = node.GetEntities();
              if constexpr (std::is_same_v<TTester, std::monostate>)
              {
                foundEntities.insert(foundEntities.end(), nodeEntities.begin(), nodeEntities.end());
              }
              else
              {
                std::ranges::copy_if(nodeEntities, std::back_inserter(foundEntities), [&, this](auto const entityID) {
                  return TestEntity(tester, entityID, entities, range);
                });
              }
            }
            return foundEntities;
          }
        }
      }

      TraverseNodesDepthFirst([&, this](auto const nodeValue) {
        auto const& nodeMinPoint = Core::GetNodeMinPoint(nodeValue);
        auto const& nodeSize = Core::GetNodeSize(nodeValue);
        if (!FloatGA::AreBoxesOverlappingByMinPoint(searchRangeMinPoint, searchRangeSize, nodeMinPoint, nodeSize, nodeOverlapTolerance))
          return TraverseControl::SkipChildren;

        if (FloatGA::DoesBoxContainBox(rangeF, nodeMinPoint, nodeSize, nodeOverlapTolerance))
        {
          if (nodeValue == rootNodeValue)
            foundEntities.reserve(EA::GetEntityCount(entities));

          TraverseNodesDepthFirst(
            [&, this](auto const childNodeValue) {
              auto const& childEntities = Core::GetNodeEntities(childNodeValue);
              if constexpr (std::is_same_v<TTester, std::monostate>)
              {
                foundEntities.insert(foundEntities.end(), childEntities.begin(), childEntities.end());
              }
              else
              {
                std::ranges::copy_if(childEntities, std::back_inserter(foundEntities), [&, this](auto const entityID) {
                  return TestEntity(tester, entityID, entities, range);
                });
              }
              return TraverseControl::Continue;
            },
            nodeValue);

          return TraverseControl::SkipChildren;
        }
        else
        {
          std::ranges::copy_if(Core::GetNodeEntities(nodeValue), std::back_inserter(foundEntities), [&, this](auto const entityID) {
            if (!boxTest(entityID))
              return false;

            return TestEntity(tester, entityID, entities, range);
          });
        }

        return TraverseControl::Continue;
      });

      return foundEntities;
    }

  private:
    static constexpr PlaneRelation GetEntityPlaneRelation(
      EA::Geometry const& entityGeometry, TScalar distanceOfOrigo, TVector const& planeNormal, TFloatScalar tolerance = GA::BASE_TOLERANCE) noexcept
    {
      if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
      {
        return GA::GetPointPlaneRelation(entityGeometry, distanceOfOrigo, planeNormal, tolerance);
      }
      else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
      {
        return FloatGA::GetBoxPlaneRelation(
          detail::ConvertBox<FloatGA, GA>(entityGeometry),
          static_cast<TFloatScalar>(distanceOfOrigo),
          detail::ConvertPoint<FloatGA, GA>(planeNormal),
          tolerance);
      }
      else
      {
        static_assert(false, "Unsupported geometry type for PlaneRelation!");
      }
      ORTHOTREE_UNREACHABLE();
    }

  public:
    // Hyperplane intersection
    //
    // Accepted tester signatures:
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlaneSearch(
      TScalar distanceOfOrigo,
      TVector const& planeNormal,
      EntityContainerView entities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TTester&& tester = {}) const noexcept
    {
      assert(GA::IsNormalizedVector(planeNormal));

      auto results = std::vector<EntityID>{};
      auto const& planeNormalF = detail::ConvertPoint<FloatGA, GA>(planeNormal);
      auto const distanceOfOrigoF = static_cast<TFloatScalar>(distanceOfOrigo);
      TraverseNodesDepthFirst([&, this](auto const nodeValue) {
        if (FloatGA::GetBoxPlaneRelation(Core::GetNodeMinPoint(nodeValue), Core::GetNodeSize(nodeValue), distanceOfOrigoF, planeNormalF, tolerance) != PlaneRelation::Hit)
          return TraverseControl::SkipChildren;

        for (auto const entityID : Core::GetNodeEntities(nodeValue))
          if (GetEntityPlaneRelation(EA::GetGeometry(entities, entityID), distanceOfOrigo, planeNormal, tolerance) == PlaneRelation::Hit)
            if (TestEntity(tester, entityID, entities, distanceOfOrigo, planeNormal))
              results.emplace_back(entityID);

        return TraverseControl::Continue;
      });

      return results;
    }

    // Hyperplane intersection using built-in plane
    //
    // Accepted tester signatures:
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlaneSearch(
      TPlane const& plane, EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const noexcept
    {
      return PlaneSearch(GA::GetPlaneOrigoDistance(plane), GA::GetPlaneNormal(plane), entities, tolerance, std::forward<TTester>(tester));
    }

    // Hyperplane intersection using built-in plane (same as PlaneSearch())
    //
    // Accepted tester signatures:
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlaneIntersection(
      TScalar distanceOfOrigo,
      TVector const& planeNormal,
      EntityContainerView entities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TTester&& tester = {}) const noexcept
    {
      return PlaneSearch(distanceOfOrigo, planeNormal, entities, tolerance, std::forward<TTester>(tester));
    }

    // Hyperplane intersection using built-in plane (same as PlaneSearch())
    //
    // Accepted tester signatures:
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlaneIntersection(
      TPlane const& plane, EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const noexcept
    {
      return PlaneSearch(plane, entities, tolerance, std::forward<TTester>(tester));
    }

    // Hyperplane segmentation, get all elements in positive side (Plane equation: dotProduct(planeNormal, point) = distanceOfOrigo)
    //
    // Accepted tester signatures:
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlanePositiveSegmentation(
      TScalar distanceOfOrigo,
      TVector const& planeNormal,
      EntityContainerView entities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TTester&& tester = {}) const noexcept
    {
      assert(GA::IsNormalizedVector(planeNormal));

      auto results = std::vector<EntityID>{};
      auto const& planeNormalF = detail::ConvertPoint<FloatGA, GA>(planeNormal);
      auto const distanceOfOrigoF = static_cast<TFloatScalar>(distanceOfOrigo);
      TraverseNodesDepthFirst([&, this](auto const nodeValue) {
        auto const nodeRelation =
          FloatGA::GetBoxPlaneRelation(Core::GetNodeMinPoint(nodeValue), Core::GetNodeSize(nodeValue), distanceOfOrigoF, planeNormalF, tolerance);

        switch (nodeRelation)
        {
        case PlaneRelation::Negative: return TraverseControl::SkipChildren;
        case PlaneRelation::Positive:
          TraverseNodesDepthFirst(
            [&, this](auto const childNodeValue) {
              if constexpr (std::is_same_v<std::monostate, TTester>)
              {
                std::ranges::copy(Core::GetNodeEntities(childNodeValue), std::back_inserter(results));
              }
              else
              {
                std::ranges::copy_if(Core::GetNodeEntities(childNodeValue), std::back_inserter(results), [&, this](auto const entityID) {
                  return TestEntity(tester, entityID, entities, distanceOfOrigo, planeNormal);
                });
              }
              return TraverseControl::Continue;
            },
            nodeValue);
          return TraverseControl::SkipChildren;

        case PlaneRelation::Hit:
          for (auto const entityID : Core::GetNodeEntities(nodeValue))
          {
            auto const entityRelation = GetEntityPlaneRelation(EA::GetGeometry(entities, entityID), distanceOfOrigo, planeNormal, tolerance);
            if (entityRelation == PlaneRelation::Negative)
              continue;

            if (TestEntity(tester, entityID, entities, distanceOfOrigo, planeNormal))
              results.emplace_back(entityID);
          }
          return TraverseControl::Continue;
        }

        ORTHOTREE_UNREACHABLE();
      });

      return results;
    }

    // Hyperplane segmentation, get all elements in positive side (Plane equation: dotProduct(planeNormal, point) = distanceOfOrigo)
    //
    // Accepted tester signatures:
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlanePositiveSegmentation(
      TPlane const& plane, EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const noexcept
    {
      return PlanePositiveSegmentation(GA::GetPlaneOrigoDistance(plane), GA::GetPlaneNormal(plane), entities, tolerance, std::forward<TTester>(tester));
    }

    // Get all entities which relation is positive or intersected by the given space boundary planes
    //
    // Accepted tester signatures:
    // * bool(EntityID)
    // * bool(EntityID, TPlane)
    // * bool(Entity)
    // * bool(Entity, TPlane)
    template<typename TTester = std::monostate>
    std::vector<EntityID> FrustumCulling(
      std::span<TPlane const> const& boundaryPlanes, EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const noexcept
    {
      auto results = std::vector<EntityID>{};
      if (boundaryPlanes.empty() || Core::GetNodeCount() == 0)
        return results;

      assert(std::all_of(boundaryPlanes.begin(), boundaryPlanes.end(), [](auto const& plane) -> bool {
        return GA::IsNormalizedVector(GA::GetPlaneNormal(plane));
      }));

      struct ConvertedPlane
      {
        TFloatScalar origoDistance;
        NodeVector normal;
      };
      std::conditional_t<std::is_same_v<FloatGA, GA>, std::monostate, std::vector<ConvertedPlane>> convertedPlanes;
      if constexpr (!std::is_same_v<FloatGA, GA>)
      {
        convertedPlanes.reserve(boundaryPlanes.size());
        for (auto const& plane : boundaryPlanes)
          convertedPlanes.push_back(
            ConvertedPlane{
              static_cast<TFloatScalar>(GA::GetPlaneOrigoDistance(plane)),
              detail::ConvertPoint<FloatGA, GA>(GA::GetPlaneNormal(plane)) });
      }

      auto const selector = [&, this](auto const nodeValue) -> PlaneRelation {
        auto const& nodeMinPoint = Core::GetNodeMinPoint(nodeValue);
        auto const& nodeSize = Core::GetNodeSize(nodeValue);
        bool hasHit = false;

        if constexpr (std::is_same_v<FloatGA, GA>)
        {
          for (auto const& plane : boundaryPlanes)
          {
            auto const relation = FloatGA::GetBoxPlaneRelation(
              nodeMinPoint,
              nodeSize,
              static_cast<TFloatScalar>(GA::GetPlaneOrigoDistance(plane)),
              GA::GetPlaneNormal(plane),
              tolerance);
            switch (relation)
            {
            case PlaneRelation::Hit: hasHit = true; break;
            case PlaneRelation::Negative: return PlaneRelation::Negative;
            case PlaneRelation::Positive: break;
            }
          }
        }
        else
        {
          for (auto const& plane : convertedPlanes)
          {
            auto const relation = FloatGA::GetBoxPlaneRelation(nodeMinPoint, nodeSize, plane.origoDistance, plane.normal, tolerance);
            switch (relation)
            {
            case PlaneRelation::Hit: hasHit = true; break;
            case PlaneRelation::Negative: return PlaneRelation::Negative;
            case PlaneRelation::Positive: break;
            }
          }
        }
        return hasHit ? PlaneRelation::Hit : PlaneRelation::Positive;
      };

      auto const procedure = [&, this](auto const nodeValue) {
        switch (selector(nodeValue))
        {
        case PlaneRelation::Negative: return TraverseControl::SkipChildren;
        case PlaneRelation::Positive:
          TraverseNodesDepthFirst(
            [&, this](auto const childNodeValue) {
              std::ranges::copy(Core::GetNodeEntities(childNodeValue), std::back_inserter(results));
              return TraverseControl::Continue;
            },
            nodeValue);
          return TraverseControl::SkipChildren;
        case PlaneRelation::Hit: break;
        }

        for (auto const entityID : Core::GetNodeEntities(nodeValue))
        {
          bool isAnyOnNegativeSide = false;
          for (auto const& plane : boundaryPlanes)
          {
            auto const relation =
              GetEntityPlaneRelation(EA::GetGeometry(entities, entityID), GA::GetPlaneOrigoDistance(plane), GA::GetPlaneNormal(plane), tolerance);
            auto const isOnPositiveSideOrHit = [&, this](auto const planeRelation) {
              switch (planeRelation)
              {
              case PlaneRelation::Hit: return TestEntity(tester, entityID, entities, plane);
              case PlaneRelation::Negative: return false;
              case PlaneRelation::Positive: return true;
              }
              return false;
            }(relation);

            isAnyOnNegativeSide |= !isOnPositiveSideOrHit;
            if (isAnyOnNegativeSide)
              break;
          }

          if (!isAnyOnNegativeSide)
            results.emplace_back(entityID);
        }

        return TraverseControl::Continue;
      };

      TraverseNodesDepthFirst(procedure);

      return results;
    }

    struct FrustumCondition
    {
      std::vector<std::pair<TPlane, bool>> boundaryPlanes; // pair<plane, isCrossingAllowed>
    };

    struct RangeCondition
    {
      TBox range;
      RangeSearchMode rangeSearchMode = RangeSearchMode::Inside;
    };

    struct PlaneIntersectionCondition
    {
      TPlane plane;
      TFloatScalar tolerance = GA::BASE_TOLERANCE;
    };
    using EntityIDCondition = std::function<bool(EntityID)>;
    using EntityCondition = std::function<bool(typename EA::Entity)>;
    using QueryCondition = std::variant<FrustumCondition, RangeCondition, PlaneIntersectionCondition, EntityIDCondition, EntityCondition>;

    static constexpr QueryCondition ByWithin(TBox const& range) noexcept { return RangeCondition{ range, RangeSearchMode::Inside }; }
    static constexpr QueryCondition ByOverlaps(TBox const& range) noexcept { return RangeCondition{ range, RangeSearchMode::Overlap }; }
    static QueryCondition ByInFrustum(std::vector<std::pair<TPlane, bool>> boundaryPlanes) noexcept
    {
      return FrustumCondition{ std::move(boundaryPlanes) };
    }
    static constexpr QueryCondition ByIntersecting(TPlane const& plane, TFloatScalar tolerance = GA::BASE_TOLERANCE) noexcept
    {
      return PlaneIntersectionCondition{ plane, tolerance };
    }
    template<typename TPredicate>
      requires(std::is_invocable_r_v<bool, TPredicate, EntityID> || std::is_invocable_r_v<bool, TPredicate, typename EA::Entity const&>)
    static QueryCondition BySatisfies(TPredicate&& condition) noexcept
    {
      if constexpr (std::is_invocable_r_v<bool, TPredicate, EntityID>)
        return EntityIDCondition(std::forward<TPredicate>(condition));
      else
        return EntityCondition(std::forward<TPredicate>(condition));
    }

    // Complex query with multiple conditions. The conditions are combined with logical AND by default, but can be switched to OR by template parameter.
    template<LogicalOperator OP = LogicalOperator::And>
    std::vector<EntityID> Query(auto const& conditions, EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE) const noexcept
    {
      auto results = std::vector<EntityID>{};
      if (Core::GetNodeCount() == 0)
        return results;

      struct ConvertedPlane
      {
        TFloatScalar origoDistance;
        NodeVector normal;
      };
      struct ConvertedRange
      {
        NodeVector minPoint;
        NodeVector size;
      };
      using ConvertedCondition = std::variant<std::vector<ConvertedPlane>, ConvertedRange, ConvertedPlane, std::monostate>;

      auto convertedConditions = std::vector<ConvertedCondition>{};
      if constexpr (std::ranges::sized_range<decltype(conditions)>)
        convertedConditions.reserve(std::ranges::size(conditions));
      for (auto const& condition : conditions)
      {
        detail::VisitVariant(
          condition,
          [&](FrustumCondition const& frustumCondition) {
            std::vector<ConvertedPlane> planes;
            planes.reserve(frustumCondition.boundaryPlanes.size());
            for (auto const& [plane, isCrossingAllowed] : frustumCondition.boundaryPlanes)
            {
              (void)isCrossingAllowed;
              planes.push_back(
                ConvertedPlane{
                  static_cast<TFloatScalar>(GA::GetPlaneOrigoDistance(plane)),
                  detail::ConvertPoint<FloatGA, GA>(GA::GetPlaneNormal(plane)) });
            }
            convertedConditions.emplace_back(std::move(planes));
          },
          [&](RangeCondition const& rangeCondition) {
            auto const& rangeF = detail::ConvertBox<FloatGA, GA>(rangeCondition.range);
            convertedConditions.emplace_back(ConvertedRange{ FloatGA::GetBoxMinPoint(rangeF), FloatGA::GetBoxSize(rangeF) });
          },
          [&](PlaneIntersectionCondition const& planeCondition) {
            convertedConditions.emplace_back(
              ConvertedPlane{
                static_cast<TFloatScalar>(GA::GetPlaneOrigoDistance(planeCondition.plane)),
                detail::ConvertPoint<FloatGA, GA>(GA::GetPlaneNormal(planeCondition.plane)) });
          },
          [&](EntityIDCondition const&) { convertedConditions.emplace_back(std::monostate{}); },
          [&](EntityCondition const&) { convertedConditions.emplace_back(std::monostate{}); });
      }

      TraverseNodesDepthFirst([&, this](auto const nodeValue) {
        // Node selection

        auto const& nodeMinPoint = Core::GetNodeMinPoint(nodeValue);
        auto const& nodeSize = Core::GetNodeSize(nodeValue);

        bool isNodePassed = false;
        std::size_t condIdx = 0;
        for (auto const& condition : conditions)
        {
          auto const& converted = convertedConditions[condIdx++];
          auto const isNodePassedCondition = detail::VisitVariant(
            condition,
            [&](FrustumCondition const&) {
              auto const& planes = std::get<std::vector<ConvertedPlane>>(converted);
              for (auto const& plane : planes)
              {
                auto const relation = FloatGA::GetBoxPlaneRelation(nodeMinPoint, nodeSize, plane.origoDistance, plane.normal, tolerance);
                switch (relation)
                {
                case PlaneRelation::Hit: return true;
                case PlaneRelation::Negative: return false;
                case PlaneRelation::Positive: break;
                }
              }
              return true;
            },
            [&](RangeCondition const& rangeCondition) {
              auto const& convRange = std::get<ConvertedRange>(converted);
              auto const nodeOverlapTolerance =
                (EA::GEOMETRY_TYPE == GeometryType::Box && rangeCondition.rangeSearchMode == RangeSearchMode::Overlap) ? -tolerance : tolerance;
              return FloatGA::AreBoxesOverlappingByMinPoint(convRange.minPoint, convRange.size, nodeMinPoint, nodeSize, nodeOverlapTolerance);
            },
            [&](PlaneIntersectionCondition const& planeCondition) {
              auto const& convPlane = std::get<ConvertedPlane>(converted);
              return FloatGA::GetBoxPlaneRelation(
                       nodeMinPoint, nodeSize, convPlane.origoDistance, convPlane.normal, planeCondition.tolerance) == PlaneRelation::Hit;
            },
            [&](EntityIDCondition const&) { return true; },
            [&](EntityCondition const&) { return true; });

          if constexpr (OP == LogicalOperator::Or)
          {
            isNodePassed |= isNodePassedCondition;
            if (isNodePassed)
              break;
          }
          else if constexpr (OP == LogicalOperator::And)
          {
            if (!isNodePassedCondition)
              return TraverseControl::SkipChildren;
          }
          else
          {
            static_assert(false, "Invalid logical operator");
          }
        }

        if constexpr (OP == LogicalOperator::Or)
        {
          if (!isNodePassed)
            return TraverseControl::SkipChildren;
        }


        // Entity selection

        for (auto const entityID : Core::GetNodeEntities(nodeValue))
        {
          bool isPassed = OP == LogicalOperator::And;
          for (auto const& condition : conditions)
          {
            auto const isConditionPassed = detail::VisitVariant(
              condition,
              [&](FrustumCondition const& frustumCondition) {
                for (auto const& [plane, isCrossingAllowed] : frustumCondition.boundaryPlanes)
                {
                  auto relation =
                    GetEntityPlaneRelation(EA::GetGeometry(entities, entityID), GA::GetPlaneOrigoDistance(plane), GA::GetPlaneNormal(plane), tolerance);
                  switch (relation)
                  {
                  case PlaneRelation::Hit:
                    if (!isCrossingAllowed)
                      return false;
                    break;
                  case PlaneRelation::Negative: return false;
                  case PlaneRelation::Positive: break;
                  }
                }
                return true;
              },
              [&](RangeCondition const& rangeCondition) {
                auto const& [range, rangeSearchMode] = rangeCondition;

                if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
                {
                  return GA::DoesBoxContainPoint(range, EA::GetGeometry(entities, entityID), tolerance);
                }
                else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
                {
                  switch (rangeSearchMode)
                  {
                  case RangeSearchMode::Inside: return GA::AreBoxesOverlapped(range, EA::GetGeometry(entities, entityID), true, false, tolerance);
                  case RangeSearchMode::Overlap: return GA::AreBoxesOverlappedStrict(range, EA::GetGeometry(entities, entityID), tolerance);
                  }
                  assert(false && "Unsupported range search mode!");
                  return false;
                }
                else
                {
                  static_assert(false, "Unsupported geometry type!");
                  return false;
                }
              },
              [&](PlaneIntersectionCondition const& planeCondition) {
                auto const& [plane, planeTolerance] = planeCondition;

                return GetEntityPlaneRelation(EA::GetGeometry(entities, entityID), GA::GetPlaneOrigoDistance(plane), GA::GetPlaneNormal(plane), planeTolerance) ==
                       PlaneRelation::Hit;
              },
              [&](EntityIDCondition const& entityIDTester) { return entityIDTester(entityID); },
              [&](EntityCondition const& entityTester) { return entityTester(EA::GetEntity(entities, entityID)); });

            if constexpr (OP == LogicalOperator::Or)
            {
              isPassed |= isConditionPassed;
              if (isPassed)
                break;
            }
            else if constexpr (OP == LogicalOperator::And)
            {
              if (!isConditionPassed)
              {
                isPassed = false;
                break;
              }
            }
            else
            {
              static_assert(false, "Invalid logical operator");
            }
          }

          if (isPassed)
            results.emplace_back(entityID);
        }

        return TraverseControl::Continue;
      });

      return results;
    }

  public: // K Nearest Neighbor
    // Get the precise distance between the entity and kNN's search point. Floating-point return value is required.
    using EntityDistanceFn = std::function<TFloatScalar(TVector const&, EntityID)>;

  private: // K Nearest Neighbor helpers
    static constexpr TFloatScalar GetValueWithToleranceUpper(TFloatScalar value, TFloatScalar tolerance = GA::BASE_TOLERANCE) noexcept
    {
      return std::fmax(tolerance, value * (TFloatScalar(1.0) + tolerance));
    }

    static constexpr TFloatScalar GetValueWithToleranceLower(TFloatScalar value, TFloatScalar tolerance = GA::BASE_TOLERANCE) noexcept
    {
      return value == 0 ? -tolerance : (value * (TFloatScalar(1.0) - tolerance));
    }

    struct EntityDistance
    {
      EntityID entityID;
      TFloatScalar distance;

      constexpr auto operator<=>(EntityDistance const& other) const noexcept { return distance <=> other.distance; }
      constexpr bool operator==(EntityDistance const& other) const noexcept { return distance == other.distance; }
    };

    struct EntityDistances
    {
      std::vector<EntityDistance> optimistic;
      std::vector<EntityDistance> pessimistic;
    };

    template<typename TEntityDistanceFn = std::monostate>
    static void AddEntityDistance(
      std::size_t neighborCount,
      TVector const& searchPoint,
      TEntityDistanceFn const& entityDistanceFn,
      auto const& nodeEntityIDs,
      EntityContainerView entities,
      TFloatScalar tolerance,
      EntityDistances& neighborEntities,
      TFloatScalar& farthestEntityDistance) noexcept
    {
      for (auto const entityID : nodeEntityIDs)
      {
        // Distances are compared as TFloatScalar: TScalar may be an integer type, whose distances are not integers
        TFloatScalar minDistance, minMaxDistance;
        if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
        {
          minDistance = static_cast<TFloatScalar>(GA::Distance(searchPoint, EA::GetGeometry(entities, entityID)));
          minMaxDistance = minDistance;
        }
        else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
        {
          auto const pbd = GA::MinMaxDistance(searchPoint, EA::GetGeometry(entities, entityID), tolerance);
          minDistance = static_cast<TFloatScalar>(pbd.min);
          minMaxDistance = static_cast<TFloatScalar>(pbd.minMax);
        }
        else
        {
          static_assert(false, "Unsupported geometry type for kNN!");
        }

        if (!(minDistance <= farthestEntityDistance))
          continue;

        if constexpr (!std::is_same_v<TEntityDistanceFn, std::monostate>)
        {
          auto const entityDistanceResult = TestEntity(entityDistanceFn, entityID, entities, searchPoint);

          using ResultType = std::decay_t<decltype(entityDistanceResult)>;
          using OptionalTrait = typename detail::IsStdOptional<ResultType>;
          if constexpr (std::is_same_v<typename OptionalTrait::BaseType, bool> || OptionalTrait::value)
          {
            if (!entityDistanceResult)
              continue;
          }

          if constexpr (std::is_same_v<typename OptionalTrait::BaseType, TScalar> || std::is_same_v<typename OptionalTrait::BaseType, TFloatScalar>)
          {
            if constexpr (OptionalTrait::value)
              minDistance = static_cast<TFloatScalar>(*entityDistanceResult);
            else
              minDistance = static_cast<TFloatScalar>(entityDistanceResult);

            if (!(minDistance <= farthestEntityDistance))
              continue;

            minMaxDistance = minDistance;
          }
        }

        if (detail::isnan(minMaxDistance))
          continue;

        auto const shouldHeapify = neighborEntities.optimistic.size() == neighborCount - 1;
        neighborEntities.optimistic.push_back({ entityID, minDistance });
        neighborEntities.pessimistic.push_back({ entityID, minMaxDistance });
        if (neighborEntities.pessimistic.size() < neighborCount)
          continue;

        if (shouldHeapify)
        {
          std::ranges::make_heap(neighborEntities.optimistic);
          std::ranges::make_heap(neighborEntities.pessimistic);

          farthestEntityDistance = GetValueWithToleranceUpper(neighborEntities.pessimistic[0].distance, tolerance);
        }
        else
        {
          std::ranges::push_heap(neighborEntities.optimistic);

          std::ranges::push_heap(neighborEntities.pessimistic);
          std::ranges::pop_heap(neighborEntities.pessimistic);
          neighborEntities.pessimistic.pop_back();

          auto nthFarthestEntityDistanceLimit = GetValueWithToleranceUpper(neighborEntities.pessimistic.front().distance, tolerance);

          if (nthFarthestEntityDistanceLimit < farthestEntityDistance)
          {
            farthestEntityDistance = nthFarthestEntityDistanceLimit;

            bool pessimisticRemoved = false;
            while (!neighborEntities.optimistic.empty() && neighborEntities.optimistic.front().distance > farthestEntityDistance)
            {
              auto const removedEntityID = neighborEntities.optimistic.front().entityID;
              auto const it =
                std::ranges::find_if(neighborEntities.pessimistic, [removedEntityID](auto const& ed) { return ed.entityID == removedEntityID; });
              if (it != neighborEntities.pessimistic.end())
              {
                neighborEntities.pessimistic.erase(it);
                pessimisticRemoved = true;
              }
              std::ranges::pop_heap(neighborEntities.optimistic);
              neighborEntities.optimistic.pop_back();
            }

            if (pessimisticRemoved)
              std::ranges::make_heap(neighborEntities.pessimistic);
          }
        }
      }
    }

    template<bool SHOULD_SORT_ENTITIES_BY_DISTANCE = true>
    static constexpr std::vector<EntityID> ConvertEntityDistanceToList(std::vector<EntityDistance>& neighborEntities, std::size_t neighborNo) noexcept
    {
      auto entityIDs = std::vector<EntityID>();
      if (neighborEntities.empty())
        return entityIDs;

      if constexpr (SHOULD_SORT_ENTITIES_BY_DISTANCE)
      {
        if (neighborEntities.size() < neighborNo)
          std::sort(neighborEntities.begin(), neighborEntities.end());
        else
          std::sort_heap(neighborEntities.begin(), neighborEntities.end());
      }

      auto const entityNo = neighborEntities.size();
      entityIDs.resize(entityNo);
      for (std::size_t i = 0; i < entityNo; ++i)
        entityIDs[i] = neighborEntities[i].entityID;

      return entityIDs;
    }

    constexpr TFloatScalar GetNodeWallDistance(TVector const& searchPoint, NodeValue nodeValue, bool isInsideConsideredAsZero) const noexcept
    {
      return FloatGA::GetBoxWallDistance(
        detail::ConvertPoint<FloatGA, GA>(searchPoint), Core::GetNodeMinPoint(nodeValue), Core::GetNodeSize(nodeValue), isInsideConsideredAsZero);
    }

  public:
    // Get K Nearest Neighbor sorted by distance (point distance should be less than maxDistanceWithin, it is used as a Tolerance check). It may
    // results more element than neighborCount, if those are in equal distance (point-like) or possible hit (box-like).
    //
    // Accepted entityDistanceFn signatures:
    // * ReturnType(EntityID)
    // * ReturnType(EntityID, TVector)
    // * ReturnType(Entity)
    // * ReturnType(Entity, TVector)
    // where ReturnType is bool | TScalar | TFloatScalar | std::optional<TScalar> | std::optional<TFloatScalar>
    template<bool SHOULD_SORT_ENTITIES_BY_DISTANCE = true, typename TEntityDistanceFn = std::monostate>
    std::vector<EntityID> GetNearestNeighbors(
      TVector const& searchPoint,
      std::size_t neighborCount,
      TScalar maxDistanceWithin,
      EntityContainerView entities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TEntityDistanceFn&& entityDistanceFn = {}) const noexcept
    {
      assert(neighborCount > 0 && "At least one neighbor must be requested!");
      if (neighborCount == 0 || Core::GetNodeCount() == 0)
        return {};
      if constexpr (std::is_floating_point_v<TScalar>)
      {
        if (detail::isnan(maxDistanceWithin))
          return {};
      }
      if (maxDistanceWithin < TScalar(0))
        return {};

      auto neighborEntities = EntityDistances{};
      neighborEntities.optimistic.reserve(neighborCount + 4);
      neighborEntities.pessimistic.reserve(neighborCount);

      // farthestEntityDistance already contains the numerical tolerance
      auto farthestEntityDistance = maxDistanceWithin == std::numeric_limits<TScalar>::max()
                                    ? std::numeric_limits<TFloatScalar>::max()
                                    : GetValueWithToleranceUpper(static_cast<TFloatScalar>(maxDistanceWithin), tolerance);
      TraverseNodesByPriority(
        [&, this](auto const nodeValue, TFloatScalar nodeDistance) -> TraverseControl {
          if (!(nodeDistance <= farthestEntityDistance))
            return TraverseControl::Terminate;

          AddEntityDistance(
            neighborCount, searchPoint, entityDistanceFn, Core::GetNodeEntities(nodeValue), entities, tolerance, neighborEntities, farthestEntityDistance);

          return TraverseControl::Continue;
        },
        [&, this](auto const nodeValue) -> std::optional<TFloatScalar> {
          auto wallDistance = GetNodeWallDistance(searchPoint, nodeValue, true);
          if (!(wallDistance <= farthestEntityDistance))
            return std::nullopt;

          return wallDistance;
        });

      return ConvertEntityDistanceToList<SHOULD_SORT_ENTITIES_BY_DISTANCE>(neighborEntities.optimistic, neighborCount);
    }

    // Get K Nearest Neighbor sorted by distance
    //
    // Accepted entityDistanceFn signatures:
    // * bool(EntityID)
    // * bool(EntityID, TVector)
    // * bool(Entity)
    // * bool(Entity, TVector)
    // * std::optional<TScalar>(EntityID)
    // * std::optional<TScalar>(EntityID, TVector)
    // * std::optional<TScalar>(Entity)
    // * std::optional<TScalar>(Entity, TVector)
    template<bool SHOULD_SORT_ENTITIES_BY_DISTANCE = true, typename TEntityDistanceFn = std::monostate>
    std::vector<EntityID> GetNearestNeighbors(
      TVector const& searchPoint,
      std::size_t neighborNo,
      EntityContainerView entities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TEntityDistanceFn&& entityDistanceFn = {}) const noexcept
    {
      return GetNearestNeighbors<SHOULD_SORT_ENTITIES_BY_DISTANCE>(
        searchPoint, neighborNo, std::numeric_limits<TScalar>::max(), entities, tolerance, std::forward<TEntityDistanceFn>(entityDistanceFn));
    }


  public:
    // Client-defined Collision detector based on indexes. AABB intersection is executed independently from this checker.
    using FCollisionDetector = std::function<bool(EntityID, EntityID)>;

    template<typename T>
    static constexpr bool IS_EXEC_MODE_V =
      std::is_same_v<std::remove_cvref_t<T>, SeqExec> || std::is_same_v<std::remove_cvref_t<T>, ExecutionTags::Parallel>;

    template<typename T>
    static constexpr bool IS_COLLISION_DETECTOR_CALLABLE_V =
      !std::is_convertible_v<std::remove_cvref_t<T>, TFloatScalar> && !IS_EXEC_MODE_V<T> &&
      std::is_invocable_r_v<bool, std::remove_cvref_t<T> const&, EntityID, EntityID>;

  private:
    template<typename T>
    static consteval bool IsCollisionDetectorArg() noexcept
    {
      using Decayed = std::remove_cvref_t<T>;
      if constexpr (std::is_same_v<Decayed, std::monostate> || std::is_same_v<Decayed, std::nullopt_t> || std::is_same_v<Decayed, std::nullptr_t>)
        return true;
      else if constexpr (detail::IsStdOptionalV<Decayed>)
        return IS_COLLISION_DETECTOR_CALLABLE_V<typename Decayed::value_type>;
      else
        return IS_COLLISION_DETECTOR_CALLABLE_V<Decayed>;
    }

  public:
    template<typename T>
    static constexpr bool IS_COLLISION_DETECTOR_ARG_V = IsCollisionDetectorArg<T>();

  private:
#ifdef ORTHOTREE__LARGE_DATASET
    using CollisionFlatIndex = std::uint64_t;
#else
    using CollisionFlatIndex = std::uint32_t;
#endif
    static constexpr CollisionFlatIndex INVALID_COLLISION_FLAT_INDEX = std::numeric_limits<CollisionFlatIndex>::max();

    static constexpr std::size_t COLLISION_BUCKET_THRESHOLD = 24;
    static constexpr std::size_t COLLISION_FAT_LEAF_CACHE_THRESHOLD = COLLISION_BUCKET_THRESHOLD * 4;
    static constexpr std::size_t COLLISION_LEAF_CROSS_DIRECT_MAX_PAIRS = 32;
    static constexpr std::size_t COLLISION_LEAF_BOX_CULL_MIN_ENTITIES = 4;
    static constexpr int COLLISION_SAH_BIN_COUNT = 8;
    static constexpr int COLLISION_MAX_MINI_BVH_DEPTH = 24;
    static constexpr std::size_t COLLISION_PARALLEL_MIN_ENTITIES = 2048;
    static constexpr std::size_t COLLISION_PARALLEL_PACK_MIN_ENTITIES = 4096;
    static constexpr std::size_t COLLISION_LARGE_LEAF_CHUNK_SIZE = 128;

    static constexpr bool SHOULD_CACHE_COLLISION_GEOMETRY_INLINE =
      std::is_trivially_copyable_v<EntityGeometry> && sizeof(EntityGeometry) <= 64;

    struct CachedCollisionEntityInline
    {
      EntityGeometry geometry;
      EntityID id;
    };

    struct CachedCollisionEntityRef
    {
      EntityID id;
    };

    using CachedCollisionEntity = std::conditional_t<SHOULD_CACHE_COLLISION_GEOMETRY_INLINE, CachedCollisionEntityInline, CachedCollisionEntityRef>;

    struct FlatCollisionNode
    {
      NodeBox box = FloatGA::MakeBoxInverted();
      CollisionFlatIndex dataBegin = 0;          // childBegin if internal, entityBegin if leaf
      CollisionFlatIndex subtreeEntityCount = 0; // entityCount if leaf, total subtree entities if internal
      uint32_t origChildCount = 0;               // 0 if leaf
      bool hasOwnChild = false;                  // totalChildCount = origChildCount + hasOwnChild
      bool canChildrenOverlap = false;

      constexpr bool IsLeaf() const noexcept { return origChildCount == 0; }
      constexpr uint32_t TotalChildCount() const noexcept { return origChildCount + (hasOwnChild ? 1u : 0u); }
      constexpr CollisionFlatIndex GetChildIndex(uint32_t childNo) const noexcept { return dataBegin + childNo; }
      constexpr CollisionFlatIndex GetOwnChildIndex() const noexcept { return dataBegin + origChildCount; }
      constexpr detail::SequenceView<CollisionFlatIndex> GetChildIndices() const noexcept
      {
        return detail::SequenceView<CollisionFlatIndex>(dataBegin, dataBegin + TotalChildCount());
      }
      constexpr detail::SequenceView<CollisionFlatIndex> GetOrigChildIndices() const noexcept
      {
        return detail::SequenceView<CollisionFlatIndex>(dataBegin, dataBegin + origChildCount);
      }
      constexpr CollisionFlatIndex EntityBegin() const noexcept { return dataBegin; }
      constexpr CollisionFlatIndex EntityCount() const noexcept { return IsLeaf() ? subtreeEntityCount : CollisionFlatIndex(0); }
    };

    struct FlatCollisionTree
    {
      std::vector<FlatCollisionNode> nodes;
      std::vector<CachedCollisionEntity> entities;

      std::span<CachedCollisionEntity const> GetSlice(FlatCollisionNode const& node) const noexcept
      {
        return std::span<CachedCollisionEntity const>(entities.data() + node.EntityBegin(), static_cast<std::size_t>(node.EntityCount()));
      }
    };

    struct CollisionPairFrame
    {
      CollisionFlatIndex idxA;
      CollisionFlatIndex idxB;
    };

    struct CollisionFlatOrigFrame
    {
      CollisionFlatIndex flatIdx;
      NodeValue origNode;
      NodeBox origBox;
    };

    struct LazyCollisionCache
    {
      FlatCollisionTree flat;
      std::conditional_t<std::is_integral_v<NodeValue>, std::vector<CollisionFlatIndex>, std::unordered_map<NodeValue, CollisionFlatIndex>> nodeToFlat;

      CollisionFlatIndex GetOrBuild(OrthoTreeQueryBase const& tree, NodeValue nodeValue, EntityContainerView entities) noexcept
      {
        if constexpr (std::is_integral_v<NodeValue>)
        {
          if (nodeToFlat.empty())
            nodeToFlat.assign(tree.Core::GetNodeCount(), INVALID_COLLISION_FLAT_INDEX);

          auto const idx = static_cast<std::size_t>(nodeValue);
          if (nodeToFlat[idx] != INVALID_COLLISION_FLAT_INDEX)
            return nodeToFlat[idx];
        }
        else
        {
          auto const it = nodeToFlat.find(nodeValue);
          if (it != nodeToFlat.end())
            return it->second;
        }

        auto const& nodeEntities = tree.Core::GetNodeEntities(nodeValue);
        auto const entityBegin = static_cast<CollisionFlatIndex>(flat.entities.size());
        auto const entityCount = static_cast<CollisionFlatIndex>(nodeEntities.size());

        auto leafBox = FloatGA::MakeBoxInverted();
        for (auto const eid : nodeEntities)
        {
          auto const ce = MakeCachedCollisionEntity(entities, eid);
          detail::UniteInBox<FloatGA, GA>(leafBox, GetCachedCollisionGeometry(ce, entities));
          flat.entities.push_back(ce);
        }

        auto const flatIdx = static_cast<CollisionFlatIndex>(flat.nodes.size());
        FlatCollisionNode leafNode{};
        leafNode.box = leafBox;
        leafNode.dataBegin = entityBegin;
        leafNode.subtreeEntityCount = entityCount;
        flat.nodes.push_back(leafNode);

        if (entityCount > COLLISION_BUCKET_THRESHOLD)
          SubdivideCollisionLeaf(flat, flatIdx, entities);

        if constexpr (std::is_integral_v<NodeValue>)
          nodeToFlat[static_cast<std::size_t>(nodeValue)] = flatIdx;
        else
          nodeToFlat.emplace(nodeValue, flatIdx);

        return flatIdx;
      }
    };

    enum class CollisionWorkKind : uint8_t
    {
      SelfNode,
      PairNodes,
      LeafSelfChunk,
      LeafCrossChunkA,
      LeafCrossChunkB
    };

    struct CollisionWorkItem
    {
      CollisionWorkKind kind = CollisionWorkKind::SelfNode;
      CollisionFlatIndex idxA = 0;
      CollisionFlatIndex idxB = 0;
      CollisionFlatIndex chunkBegin = 0;
      CollisionFlatIndex chunkEnd = 0;
      uint64_t weight = 0;

      constexpr bool operator<(CollisionWorkItem const& other) const noexcept { return weight < other.weight; }
    };

    template<typename TDetector, typename TFn>
    static constexpr decltype(auto) DispatchCollisionDetector(TDetector const& detector, TFn&& fn) noexcept
    {
      using Decayed = std::remove_cvref_t<TDetector>;
      if constexpr (std::is_same_v<Decayed, std::monostate> || std::is_same_v<Decayed, std::nullopt_t> || std::is_same_v<Decayed, std::nullptr_t>)
        return fn(std::monostate{});
      else if constexpr (detail::IsStdOptionalV<Decayed>)
        return detector.has_value() ? DispatchCollisionDetector(*detector, std::forward<TFn>(fn)) : fn(std::monostate{});
      else if constexpr (std::is_pointer_v<Decayed> || detail::IsStdFunctionV<Decayed>)
        return static_cast<bool>(detector) ? fn(detector) : fn(std::monostate{});
      else
        return fn(detector);
    }

    static constexpr CachedCollisionEntity MakeCachedCollisionEntity([[maybe_unused]] EntityContainerView entities, EntityID id) noexcept
    {
      if constexpr (SHOULD_CACHE_COLLISION_GEOMETRY_INLINE)
        return CachedCollisionEntity{ EA::GetGeometry(entities, id), id };
      else
        return CachedCollisionEntity{ id };
    }

    static constexpr decltype(auto) GetCachedCollisionGeometry(
      CachedCollisionEntity const& e, [[maybe_unused]] EntityContainerView entities) noexcept
    {
      if constexpr (SHOULD_CACHE_COLLISION_GEOMETRY_INLINE)
        return (e.geometry);
      else
        return EA::GetGeometry(entities, e.id);
    }

    static constexpr NodeBox GetCollisionNodeBoxSafe(OrthoTreeQueryBase const& tree, NodeValue nodeValue) noexcept
    {
      return FloatGA::InflateBoxForRounding(tree.Core::GetNodeBox(nodeValue));
    }

    static constexpr NodeBox GetCollisionRootBoxSafe(
      OrthoTreeQueryBase const& tree, NodeValue rootNodeValue, [[maybe_unused]] EntityContainerView entities) noexcept
    {
      NodeBox rootBox;
      if constexpr (requires {
                      CONFIG::NODE_GEOMETRY_STORAGE;
                      CONFIG::ALLOW_OUT_OF_SPACE_INSERTION;
                    })
      {
        if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None && CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
        {
          rootBox = detail::ConvertBox<FloatGA, GA>(tree.GetBox());
          FloatGA::UniteBoxes(rootBox, tree.Core::GetNodeBox(rootNodeValue));
        }
        else
        {
          rootBox = tree.Core::GetNodeBox(rootNodeValue);
        }

        rootBox = FloatGA::InflateBoxForRounding(rootBox);

        if constexpr (CONFIG::NODE_GEOMETRY_STORAGE != NodeGeometryStorage::MBR && CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
        {
          if (!tree.Core::IsNodeEntitiesEmpty(rootNodeValue))
          {
            for (auto const eid : tree.Core::GetNodeEntities(rootNodeValue))
              detail::UniteInBox<FloatGA, GA>(rootBox, EA::GetGeometry(entities, eid));
          }
        }
      }
      else
      {
        rootBox = FloatGA::InflateBoxForRounding(tree.Core::GetNodeBox(rootNodeValue));
      }

      return rootBox;
    }

    static constexpr bool ShouldSplitCollisionA(FlatCollisionNode const& nodeA, FlatCollisionNode const& nodeB) noexcept
    {
      auto const extA = FloatGA::GetBoxExtentSum(nodeA.box);
      auto const extB = FloatGA::GetBoxExtentSum(nodeB.box);
      return extA > extB || (extA == extB && nodeA.subtreeEntityCount >= nodeB.subtreeEntityCount);
    }

    static constexpr bool AreNodeBoxesOverlappingForCollision(NodeBox const& a, NodeBox const& b, TFloatScalar tolerance) noexcept
    {
      if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
        return FloatGA::AreBoxesWithinDistance(a, b, tolerance);
      else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
        return FloatGA::AreBoxesOverlappingWithTolerance(a, b, tolerance);
      else
        static_assert(sizeof(EA) == 0, "Unsupported geometry type!");
    }

    static constexpr bool DoesEntityOverlapBoxForCollision(EntityGeometry const& geom, NodeBox const& box, TFloatScalar tolerance) noexcept
    {
      if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
        return FloatGA::IsPointWithinBoxDistance(detail::ConvertPoint<FloatGA, GA>(geom), box, tolerance);
      else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
        return FloatGA::AreBoxesOverlappingWithTolerance(detail::ConvertBox<FloatGA, GA>(geom), box, tolerance);
      else
        static_assert(sizeof(EA) == 0, "Unsupported geometry type!");
    }

    static constexpr bool AreEntitiesColliding(EntityGeometry const& a, EntityGeometry const& b, TFloatScalar tolerance) noexcept
    {
      if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
      {
        if (detail::isnan(tolerance))
          return false;
        return GA::ArePointsEqual(a, b, tolerance > TFloatScalar(0) ? tolerance : TFloatScalar(0));
      }
      else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
      {
        return GA::AreBoxesOverlappedStrict(a, b, tolerance);
      }
      else
      {
        static_assert(sizeof(EA) == 0, "Unsupported geometry type!");
      }
    }

    static constexpr TFloatScalar GetEntityCenterC(EntityGeometry const& entityGeometry, dim_t dimensionID) noexcept
    {
      if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
        return static_cast<TFloatScalar>(GA::GetPointC(entityGeometry, dimensionID));
      else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
      {
        if constexpr (requires { GA::GetBoxCenterC(entityGeometry, dimensionID); })
          return GA::GetBoxCenterC(entityGeometry, dimensionID);
        else
          return static_cast<TFloatScalar>(GA::GetBoxMinC(entityGeometry, dimensionID)) * TFloatScalar(0.5) +
                 static_cast<TFloatScalar>(GA::GetBoxMaxC(entityGeometry, dimensionID)) * TFloatScalar(0.5);
      }
      else
        static_assert(sizeof(EA) == 0, "Unsupported geometry type!");
    }

    static constexpr TFloatScalar GetBoxSplitCostMetric(NodeBox const& box, [[maybe_unused]] bool useLinearMetric = false) noexcept
    {
      if constexpr (GA::DIMENSION_NO == 1)
      {
        return static_cast<TFloatScalar>(FloatGA::GetBoxMaxC(box, 0) - FloatGA::GetBoxMinC(box, 0));
      }
      else if constexpr (GA::DIMENSION_NO == 2)
      {
        return static_cast<TFloatScalar>(
          (FloatGA::GetBoxMaxC(box, 0) - FloatGA::GetBoxMinC(box, 0)) + (FloatGA::GetBoxMaxC(box, 1) - FloatGA::GetBoxMinC(box, 1)));
      }
      else if constexpr (GA::DIMENSION_NO == 3)
      {
        auto const dx = static_cast<TFloatScalar>(FloatGA::GetBoxMaxC(box, 0) - FloatGA::GetBoxMinC(box, 0));
        auto const dy = static_cast<TFloatScalar>(FloatGA::GetBoxMaxC(box, 1) - FloatGA::GetBoxMinC(box, 1));
        auto const dz = static_cast<TFloatScalar>(FloatGA::GetBoxMaxC(box, 2) - FloatGA::GetBoxMinC(box, 2));
        if (useLinearMetric)
          return dx + dy + dz;
        return dx * dy + dy * dz + dz * dx;
      }
      else
      {
        return FloatGA::GetBoxExtentSum(box);
      }
    }

    template<bool CANONICALIZE, bool SWAP_OUTPUT, typename TCollisionDetector>
    static constexpr void EmitCollisionPair(
      EntityID idA, EntityID idB, TCollisionDetector const& detector, std::vector<std::pair<EntityID, EntityID>>& out) noexcept
    {
      if constexpr (SWAP_OUTPUT)
        std::swap(idA, idB);

      if constexpr (CANONICALIZE && std::totally_ordered<EntityID>)
      {
        if (idB < idA)
          std::swap(idA, idB);
      }

      if constexpr (!std::is_same_v<TCollisionDetector, std::monostate>)
      {
        if (!detector(idA, idB))
          return;
      }

      out.emplace_back(idA, idB);
    }

    // In-place binary binned-SAH bucketizer (modeled on StaticBVHLinearCore::BuildBVH)
    static void SubdivideCollisionLeaf(FlatCollisionTree& flatTree, CollisionFlatIndex rootLeafIdx, EntityContainerView entities) noexcept
    {
      using FloatScalar = TFloatScalar;
      struct BuildTask
      {
        CollisionFlatIndex nodeIdx;
        int depth;
      };

      auto const initialNodeCount = flatTree.nodes.size();
      std::vector<BuildTask> buildStack;
      buildStack.reserve(64);
      buildStack.push_back({ rootLeafIdx, 0 });

      while (!buildStack.empty())
      {
        auto const [nodeIdx, depth] = buildStack.back();
        buildStack.pop_back();

        auto const begin = flatTree.nodes[nodeIdx].EntityBegin();
        auto const count = flatTree.nodes[nodeIdx].EntityCount();
        auto slice = std::span<CachedCollisionEntity>(flatTree.entities.data() + begin, static_cast<std::size_t>(count));

        auto finalizeLeaf = [&]() noexcept {
          auto box = FloatGA::MakeBoxInverted();
          for (auto const& e : slice)
            detail::UniteInBox<FloatGA, GA>(box, GetCachedCollisionGeometry(e, entities));
          flatTree.nodes[nodeIdx].box = box;
          flatTree.nodes[nodeIdx].subtreeEntityCount = count;
        };

        if (count <= COLLISION_BUCKET_THRESHOLD || depth >= COLLISION_MAX_MINI_BVH_DEPTH)
        {
          finalizeLeaf();
          continue;
        }

        std::array<FloatScalar, GA::DIMENSION_NO> cMin, cMax;
        cMin.fill(std::numeric_limits<FloatScalar>::max());
        cMax.fill(std::numeric_limits<FloatScalar>::lowest());
        for (auto const& e : slice)
        {
          auto const& geom = GetCachedCollisionGeometry(e, entities);
          for (dim_t d = 0; d < GA::DIMENSION_NO; ++d)
          {
            auto const c = GetEntityCenterC(geom, d);
            if (c < cMin[d])
              cMin[d] = c;
            if (c > cMax[d])
              cMax[d] = c;
          }
        }

        bool useLinearMetric = false;
        if constexpr (GA::DIMENSION_NO == 3)
        {
          int nonDegenerateAxes = 0;
          for (dim_t d = 0; d < 3; ++d)
          {
            auto const s = cMax[d] - cMin[d];
            if (detail::isfinite(s) && s > FloatScalar(0))
              ++nonDegenerateAxes;
          }
          useLinearMetric = (nonDegenerateAxes < 2);
        }

        dim_t bestAxis = 0;
        FloatScalar bestSplitPos = {};
        FloatScalar bestCost = std::numeric_limits<FloatScalar>::max();
        bool foundSplit = false;

        auto const evaluateAxis = [&](dim_t axis) noexcept {
          auto const axisSpan = cMax[axis] - cMin[axis];
          auto const scaleRef = std::max<FloatScalar>(FloatScalar(1), std::abs(cMin[axis]) + std::abs(cMax[axis]));
          if (!detail::isfinite(axisSpan) || !(axisSpan > std::numeric_limits<FloatScalar>::epsilon() * scaleRef))
            return;

          struct Bin
          {
            std::size_t count = 0;
            NodeBox bounds = FloatGA::MakeBoxInverted();
          };
          std::array<Bin, COLLISION_SAH_BIN_COUNT> bins{};

          auto const invSpan = FloatScalar(COLLISION_SAH_BIN_COUNT) / axisSpan;
          for (auto const& e : slice)
          {
            auto const& geom = GetCachedCollisionGeometry(e, entities);
            auto const c = GetEntityCenterC(geom, axis);
            int binIdx = 0;
            if (detail::isfinite(c))
              binIdx = std::clamp(static_cast<int>((c - cMin[axis]) * invSpan), 0, COLLISION_SAH_BIN_COUNT - 1);
            ++bins[binIdx].count;
            detail::UniteInBox<FloatGA, GA>(bins[binIdx].bounds, geom);
          }

          std::array<FloatScalar, COLLISION_SAH_BIN_COUNT - 1> leftMetric{};
          std::array<std::size_t, COLLISION_SAH_BIN_COUNT - 1> leftCount{};
          {
            auto prefixBox = FloatGA::MakeBoxInverted();
            std::size_t sum = 0;
            for (int i = 0; i < COLLISION_SAH_BIN_COUNT - 1; ++i)
            {
              sum += bins[i].count;
              leftCount[i] = sum;
              if (bins[i].count > 0)
                FloatGA::UniteBoxes(prefixBox, bins[i].bounds);
              leftMetric[i] = sum > 0 ? GetBoxSplitCostMetric(prefixBox, useLinearMetric) : FloatScalar(0);
            }
          }
          {
            auto suffixBox = FloatGA::MakeBoxInverted();
            std::size_t sum = 0;
            auto const binWidth = axisSpan / FloatScalar(COLLISION_SAH_BIN_COUNT);
            for (int i = COLLISION_SAH_BIN_COUNT - 1; i > 0; --i)
            {
              sum += bins[i].count;
              if (bins[i].count > 0)
                FloatGA::UniteBoxes(suffixBox, bins[i].bounds);

              auto const lCount = leftCount[i - 1];
              if (lCount == 0 || sum == 0)
                continue;

              auto const cost = FloatScalar(lCount) * leftMetric[i - 1] + FloatScalar(sum) * GetBoxSplitCostMetric(suffixBox, useLinearMetric);
              if (cost < bestCost)
              {
                bestCost = cost;
                bestAxis = axis;
                bestSplitPos = cMin[axis] + binWidth * FloatScalar(i);
                foundSplit = true;
              }
            }
          }
        };

        if constexpr (GA::DIMENSION_NO <= 4)
        {
          for (dim_t d = 0; d < GA::DIMENSION_NO; ++d)
            evaluateAxis(d);
        }
        else
        {
          dim_t bestCandidateAxis = 0;
          FloatScalar bestRelSpan = FloatScalar(-1);
          for (dim_t d = 0; d < GA::DIMENSION_NO; ++d)
          {
            auto const s = cMax[d] - cMin[d];
            auto const scaleRef = std::max<FloatScalar>(FloatScalar(1), std::abs(cMin[d]) + std::abs(cMax[d]));
            if (detail::isfinite(s) && detail::isfinite(scaleRef) && s > std::numeric_limits<FloatScalar>::epsilon() * scaleRef)
            {
              auto const relSpan = s / scaleRef;
              if (relSpan > bestRelSpan)
              {
                bestRelSpan = relSpan;
                bestCandidateAxis = d;
              }
            }
          }
          evaluateAxis(bestCandidateAxis);
          if (!foundSplit)
          {
            for (dim_t d = 0; d < GA::DIMENSION_NO && !foundSplit; ++d)
            {
              if (d != bestCandidateAxis)
                evaluateAxis(d);
            }
          }
        }

        if (!foundSplit)
        {
          finalizeLeaf();
          continue;
        }

        auto const partIt = std::partition(slice.begin(), slice.end(), [&](CachedCollisionEntity const& e) noexcept {
          return GetEntityCenterC(GetCachedCollisionGeometry(e, entities), bestAxis) < bestSplitPos;
        });
        auto const leftCount = static_cast<CollisionFlatIndex>(partIt - slice.begin());
        if (leftCount == 0 || leftCount == count)
        {
          finalizeLeaf();
          continue;
        }

        auto const rightCount = count - leftCount;
        auto const childBegin = static_cast<CollisionFlatIndex>(flatTree.nodes.size());

        flatTree.nodes[nodeIdx].dataBegin = childBegin;
        flatTree.nodes[nodeIdx].origChildCount = 2;
        flatTree.nodes[nodeIdx].hasOwnChild = false;
        flatTree.nodes[nodeIdx].canChildrenOverlap = true;

        FlatCollisionNode leftNode{};
        leftNode.dataBegin = begin;
        leftNode.subtreeEntityCount = leftCount;

        FlatCollisionNode rightNode{};
        rightNode.dataBegin = begin + leftCount;
        rightNode.subtreeEntityCount = rightCount;

        flatTree.nodes.push_back(leftNode);
        flatTree.nodes.push_back(rightNode);

        buildStack.push_back({ childBegin + 1, depth + 1 });
        buildStack.push_back({ childBegin, depth + 1 });
      }

      auto const rollUpNode = [&](CollisionFlatIndex idx) noexcept {
        auto& node = flatTree.nodes[idx];
        if (node.IsLeaf())
          return;

        auto mergedBox = FloatGA::MakeBoxInverted();
        CollisionFlatIndex totalEntities = 0;
        for (auto const cIdx : node.GetChildIndices())
        {
          auto const& child = flatTree.nodes[cIdx];
          if (child.subtreeEntityCount > 0)
          {
            FloatGA::UniteBoxes(mergedBox, child.box);
            totalEntities += child.subtreeEntityCount;
          }
        }
        node.box = mergedBox;
        node.subtreeEntityCount = totalEntities;
      };

      for (std::size_t i = flatTree.nodes.size(); i-- > initialNodeCount;)
        rollUpNode(static_cast<CollisionFlatIndex>(i));
      rollUpNode(rootLeafIdx);
    }

    template<typename TExecMode>
    static FlatCollisionTree BuildFlatCollisionTree(
      OrthoTreeQueryBase const& tree, EntityContainerView entities, TFloatScalar tolerance, [[maybe_unused]] TExecMode execMode) noexcept
    {
      FlatCollisionTree flatTree;
      auto const sourceNodeCount = tree.Core::GetNodeCount();
      if (sourceNodeCount == 0 || EA::GetEntityCount(entities) == 0)
        return flatTree;

      bool const canOrigChildrenOverlap = Core::AreChildNodesOverlapping() ||
        (EA::GEOMETRY_TYPE == GeometryType::Point && tolerance > TFloatScalar(0)) ||
        (EA::GEOMETRY_TYPE == GeometryType::Box && tolerance < TFloatScalar(0));
      flatTree.nodes.reserve(sourceNodeCount + sourceNodeCount / 4 + 1);

      struct LeafPackTask
      {
        CollisionFlatIndex flatNodeIdx;
        NodeValue sourceNode;
        CollisionFlatIndex entityBegin;
        CollisionFlatIndex entityCount;
      };

      struct BfsItem
      {
        CollisionFlatIndex flatIdx;
        NodeValue srcNode;
      };

      std::vector<LeafPackTask> leafPacks;
      leafPacks.reserve(sourceNodeCount);

      std::vector<BfsItem> bfsQueue;
      bfsQueue.reserve(sourceNodeCount);

      flatTree.nodes.emplace_back();
      bfsQueue.push_back({ 0, tree.Core::GetRootNodeValue() });

      CollisionFlatIndex totalEntityCount = 0;

      for (std::size_t qIdx = 0; qIdx < bfsQueue.size(); ++qIdx)
      {
        auto const flatIdx = bfsQueue[qIdx].flatIdx;
        auto const srcNode = bfsQueue[qIdx].srcNode;
        auto const& srcChildren = tree.Core::GetNodeChildren(srcNode);
        auto const& srcEntities = tree.Core::GetNodeEntities(srcNode);

        auto const origChildCount = static_cast<uint32_t>(srcChildren.size());
        auto const ownEntityCount = static_cast<CollisionFlatIndex>(srcEntities.size());

        if (origChildCount == 0)
        {
          if (ownEntityCount > 0)
          {
            auto const eBegin = totalEntityCount;
            totalEntityCount += ownEntityCount;
            flatTree.nodes[flatIdx].dataBegin = eBegin;
            flatTree.nodes[flatIdx].subtreeEntityCount = ownEntityCount;
            leafPacks.push_back({ flatIdx, srcNode, eBegin, ownEntityCount });
          }
        }
        else
        {
          auto const childBegin = static_cast<CollisionFlatIndex>(flatTree.nodes.size());
          bool const hasOwnEntities = ownEntityCount > 0;

          flatTree.nodes[flatIdx].dataBegin = childBegin;
          flatTree.nodes[flatIdx].origChildCount = origChildCount;
          flatTree.nodes[flatIdx].hasOwnChild = hasOwnEntities;
          flatTree.nodes[flatIdx].canChildrenOverlap = canOrigChildrenOverlap;

          for (NodeIDCR childID : srcChildren)
          {
            auto const childFlatIdx = static_cast<CollisionFlatIndex>(flatTree.nodes.size());
            flatTree.nodes.emplace_back();
            bfsQueue.push_back({ childFlatIdx, tree.Core::GetNodeValue(childID) });
          }

          if (hasOwnEntities)
          {
            auto const ownIdx = static_cast<CollisionFlatIndex>(flatTree.nodes.size());
            auto const eBegin = totalEntityCount;
            totalEntityCount += ownEntityCount;

            FlatCollisionNode ownLeaf{};
            ownLeaf.dataBegin = eBegin;
            ownLeaf.subtreeEntityCount = ownEntityCount;
            flatTree.nodes.push_back(ownLeaf);
            leafPacks.push_back({ ownIdx, srcNode, eBegin, ownEntityCount });
          }
        }
      }

      if (totalEntityCount == 0)
        return flatTree;

      if constexpr (std::is_default_constructible_v<CachedCollisionEntity>)
      {
        flatTree.entities.resize(static_cast<std::size_t>(totalEntityCount));

        auto const packLeaf = [&](LeafPackTask const& task) noexcept {
          auto const& srcEntities = tree.Core::GetNodeEntities(task.sourceNode);
          auto leafBox = FloatGA::MakeBoxInverted();
          auto writePos = static_cast<std::size_t>(task.entityBegin);
          for (auto const eid : srcEntities)
          {
            auto const ce = MakeCachedCollisionEntity(entities, eid);
            detail::UniteInBox<FloatGA, GA>(leafBox, GetCachedCollisionGeometry(ce, entities));
            flatTree.entities[writePos++] = ce;
          }
          flatTree.nodes[task.flatNodeIdx].box = leafBox;
        };

        if constexpr (std::is_same_v<TExecMode, ExecutionTags::Parallel>)
        {
          if (totalEntityCount >= COLLISION_PARALLEL_PACK_MIN_ENTITIES && leafPacks.size() >= 8)
          {
            ORTHOTREE_EXEC_POL_DEF(eppack);
            std::for_each(ORTHOTREE_EXEC_POL_ADD(eppack) leafPacks.begin(), leafPacks.end(), packLeaf);
          }
          else
          {
            for (auto const& task : leafPacks)
              packLeaf(task);
          }
        }
        else
        {
          for (auto const& task : leafPacks)
            packLeaf(task);
        }
      }
      else
      {
        flatTree.entities.reserve(static_cast<std::size_t>(totalEntityCount));
        for (auto const& task : leafPacks)
        {
          auto const& srcEntities = tree.Core::GetNodeEntities(task.sourceNode);
          auto leafBox = FloatGA::MakeBoxInverted();
          for (auto const eid : srcEntities)
          {
            auto const ce = MakeCachedCollisionEntity(entities, eid);
            detail::UniteInBox<FloatGA, GA>(leafBox, GetCachedCollisionGeometry(ce, entities));
            flatTree.entities.push_back(ce);
          }
          flatTree.nodes[task.flatNodeIdx].box = leafBox;
        }
      }

      auto const initialNodeCount = flatTree.nodes.size();
      for (auto const& task : leafPacks)
      {
        if (task.entityCount > COLLISION_BUCKET_THRESHOLD)
          SubdivideCollisionLeaf(flatTree, task.flatNodeIdx, entities);
      }

      for (std::size_t i = initialNodeCount; i-- > 0;)
      {
        auto& node = flatTree.nodes[i];
        if (node.IsLeaf())
          continue;

        auto mergedBox = FloatGA::MakeBoxInverted();
        CollisionFlatIndex subCount = 0;
        for (auto const cIdx : node.GetChildIndices())
        {
          auto const& child = flatTree.nodes[cIdx];
          if (child.subtreeEntityCount > 0)
          {
            FloatGA::UniteBoxes(mergedBox, child.box);
            subCount += child.subtreeEntityCount;
          }
        }
        node.box = mergedBox;
        node.subtreeEntityCount = subCount;
      }

      return flatTree;
    }

    template<typename TCollisionDetector>
    static void TestCollisionLeafSelf(
      std::span<CachedCollisionEntity const> slice,
      EntityContainerView entities,
      TFloatScalar tolerance,
      TCollisionDetector const& detector,
      std::vector<std::pair<EntityID, EntityID>>& out,
      std::size_t iBegin = 0,
      std::size_t iEnd = std::numeric_limits<std::size_t>::max()) noexcept
    {
      auto const n = slice.size();
      auto const end = std::min(iEnd, n);
      for (std::size_t i = iBegin; i < end; ++i)
      {
        auto const& gA = GetCachedCollisionGeometry(slice[i], entities);
        auto const idA = slice[i].id;
        for (std::size_t j = i + 1; j < n; ++j)
        {
          if (AreEntitiesColliding(gA, GetCachedCollisionGeometry(slice[j], entities), tolerance))
            EmitCollisionPair<true, false>(idA, slice[j].id, detector, out);
        }
      }
    }

    template<typename TItem>
    static constexpr EntityID GetCollisionItemID(TItem const& item) noexcept
    {
      if constexpr (std::is_same_v<TItem, EntityID>)
        return item;
      else
        return item.id;
    }

    template<typename TItem>
    static constexpr decltype(auto) GetCollisionItemGeometry(TItem const& item, EntityContainerView entities) noexcept
    {
      if constexpr (std::is_same_v<TItem, EntityID>)
        return EA::GetGeometry(entities, item);
      else
        return GetCachedCollisionGeometry(item, entities);
    }

    template<typename TItem>
    static constexpr CachedCollisionEntity ToCachedCollisionEntity(TItem const& item, EntityContainerView entities) noexcept
    {
      if constexpr (std::is_same_v<TItem, EntityID>)
        return MakeCachedCollisionEntity(entities, item);
      else
        return item;
    }

    template<bool CANONICALIZE, bool SWAP_OUTPUT, typename TItemA, typename TItemB, typename TCollisionDetector>
    static void TestCollisionLeafCross(
      std::span<TItemA const> sliceA,
      NodeBox const& boxA,
      EntityContainerView entitiesA,
      std::span<TItemB const> sliceB,
      NodeBox const& boxB,
      EntityContainerView entitiesB,
      TFloatScalar tolerance,
      TCollisionDetector const& detector,
      std::vector<std::pair<EntityID, EntityID>>& out) noexcept
    {
      auto const nA = sliceA.size();
      auto const nB = sliceB.size();
      if (nA == 0 || nB == 0)
        return;

      if (nA > nB)
      {
        TestCollisionLeafCross<CANONICALIZE, !SWAP_OUTPUT>(sliceB, boxB, entitiesB, sliceA, boxA, entitiesA, tolerance, detector, out);
        return;
      }

      if (nA > COLLISION_BUCKET_THRESHOLD || nA * nB <= COLLISION_LEAF_CROSS_DIRECT_MAX_PAIRS)
      {
        for (auto const& a : sliceA)
        {
          auto const& gA = GetCollisionItemGeometry(a, entitiesA);
          if (nB > COLLISION_LEAF_BOX_CULL_MIN_ENTITIES && !DoesEntityOverlapBoxForCollision(gA, boxB, tolerance))
            continue;

          auto const idA = GetCollisionItemID(a);
          for (auto const& b : sliceB)
          {
            if (AreEntitiesColliding(gA, GetCollisionItemGeometry(b, entitiesB), tolerance))
              EmitCollisionPair<CANONICALIZE, SWAP_OUTPUT>(idA, GetCollisionItemID(b), detector, out);
          }
        }
        return;
      }

      std::array<std::optional<CachedCollisionEntity>, COLLISION_BUCKET_THRESHOLD> filtA;
      std::size_t countA = 0;
      auto tightA = FloatGA::MakeBoxInverted();

      for (auto const& a : sliceA)
      {
        auto const& gA = GetCollisionItemGeometry(a, entitiesA);
        if (DoesEntityOverlapBoxForCollision(gA, boxB, tolerance))
        {
          filtA[countA++].emplace(ToCachedCollisionEntity(a, entitiesA));
          detail::UniteInBox<FloatGA, GA>(tightA, gA);
        }
      }

      if (countA == 0)
        return;

      if (countA == 1)
      {
        auto const& gA = GetCachedCollisionGeometry(*filtA[0], entitiesA);
        auto const idA = filtA[0]->id;
        for (auto const& b : sliceB)
        {
          if (AreEntitiesColliding(gA, GetCollisionItemGeometry(b, entitiesB), tolerance))
            EmitCollisionPair<CANONICALIZE, SWAP_OUTPUT>(idA, GetCollisionItemID(b), detector, out);
        }
        return;
      }

      for (auto const& b : sliceB)
      {
        auto const& gB = GetCollisionItemGeometry(b, entitiesB);
        if (!DoesEntityOverlapBoxForCollision(gB, tightA, tolerance))
          continue;

        auto const idB = GetCollisionItemID(b);
        for (std::size_t i = 0; i < countA; ++i)
        {
          if (AreEntitiesColliding(GetCachedCollisionGeometry(*filtA[i], entitiesA), gB, tolerance))
            EmitCollisionPair<CANONICALIZE, SWAP_OUTPUT>(filtA[i]->id, idB, detector, out);
        }
      }
    }

    template<bool CANONICALIZE, bool SWAP_OUTPUT, typename TCollisionDetector>
    static void CollidePairFlat(
      FlatCollisionTree const& treeA,
      EntityContainerView entitiesA,
      FlatCollisionTree const& treeB,
      EntityContainerView entitiesB,
      CollisionFlatIndex rootA,
      CollisionFlatIndex rootB,
      TFloatScalar tolerance,
      TCollisionDetector const& detector,
      std::vector<CollisionPairFrame>& pairStack,
      std::vector<std::pair<EntityID, EntityID>>& out) noexcept
    {
      auto const& startA = treeA.nodes[rootA];
      auto const& startB = treeB.nodes[rootB];
      if (
        startA.subtreeEntityCount == 0 || startB.subtreeEntityCount == 0 ||
        !AreNodeBoxesOverlappingForCollision(startA.box, startB.box, tolerance))
        return;

      auto const stackBase = pairStack.size();
      pairStack.push_back({ rootA, rootB });

      while (pairStack.size() > stackBase)
      {
        auto const [idxA, idxB] = pairStack.back();
        pairStack.pop_back();

        auto const& nodeA = treeA.nodes[idxA];
        auto const& nodeB = treeB.nodes[idxB];
        bool const leafA = nodeA.IsLeaf();
        bool const leafB = nodeB.IsLeaf();

        if (leafA && leafB)
        {
          TestCollisionLeafCross<CANONICALIZE, SWAP_OUTPUT>(
            treeA.GetSlice(nodeA), nodeA.box, entitiesA, treeB.GetSlice(nodeB), nodeB.box, entitiesB, tolerance, detector, out);
        }
        else if (!leafA && (leafB || ShouldSplitCollisionA(nodeA, nodeB)))
        {
          for (auto const cIdx : nodeA.GetChildIndices())
          {
            auto const& childA = treeA.nodes[cIdx];
            if (childA.subtreeEntityCount > 0 && AreNodeBoxesOverlappingForCollision(childA.box, nodeB.box, tolerance))
              pairStack.push_back({ cIdx, idxB });
          }
        }
        else
        {
          for (auto const cIdx : nodeB.GetChildIndices())
          {
            auto const& childB = treeB.nodes[cIdx];
            if (childB.subtreeEntityCount > 0 && AreNodeBoxesOverlappingForCollision(nodeA.box, childB.box, tolerance))
              pairStack.push_back({ idxA, cIdx });
          }
        }
      }
    }

    template<typename TCollisionDetector>
    static void CollideSelfFlat(
      FlatCollisionTree const& tree,
      EntityContainerView entities,
      CollisionFlatIndex rootIdx,
      TFloatScalar tolerance,
      TCollisionDetector const& detector,
      std::vector<CollisionFlatIndex>& selfStack,
      std::vector<CollisionPairFrame>& pairStack,
      std::vector<std::pair<EntityID, EntityID>>& out) noexcept
    {
      auto const stackBase = selfStack.size();
      selfStack.push_back(rootIdx);

      while (selfStack.size() > stackBase)
      {
        auto const idx = selfStack.back();
        selfStack.pop_back();

        auto const& node = tree.nodes[idx];
        if (node.subtreeEntityCount <= 1)
          continue;

        if (node.IsLeaf())
        {
          TestCollisionLeafSelf(tree.GetSlice(node), entities, tolerance, detector, out);
          continue;
        }

        if (node.hasOwnChild)
        {
          auto const ownIdx = node.GetOwnChildIndex();
          auto const& ownNode = tree.nodes[ownIdx];
          if (ownNode.subtreeEntityCount > 0)
          {
            for (auto const cIdx : node.GetOrigChildIndices())
            {
              auto const& cNode = tree.nodes[cIdx];
              if (cNode.subtreeEntityCount > 0 && AreNodeBoxesOverlappingForCollision(ownNode.box, cNode.box, tolerance))
                CollidePairFlat<true, false>(tree, entities, tree, entities, ownIdx, cIdx, tolerance, detector, pairStack, out);
            }
          }
        }

        if (node.canChildrenOverlap)
        {
          for (uint32_t i = 0; i < node.origChildCount; ++i)
          {
            auto const c1 = node.GetChildIndex(i);
            auto const& n1 = tree.nodes[c1];
            if (n1.subtreeEntityCount == 0)
              continue;

            for (uint32_t j = i + 1; j < node.origChildCount; ++j)
            {
              auto const c2 = node.GetChildIndex(j);
              auto const& n2 = tree.nodes[c2];
              if (n2.subtreeEntityCount > 0 && AreNodeBoxesOverlappingForCollision(n1.box, n2.box, tolerance))
                CollidePairFlat<true, false>(tree, entities, tree, entities, c1, c2, tolerance, detector, pairStack, out);
            }
          }
        }

        for (auto const cIdx : node.GetChildIndices())
        {
          if (tree.nodes[cIdx].subtreeEntityCount > 1)
            selfStack.push_back(cIdx);
        }
      }
    }

    template<bool SWAP_OUTPUT, typename TCollisionDetector>
    static void CollideFlatVsOriginal(
      LazyCollisionCache const& flatCache,
      CollisionFlatIndex rootFlatIdx,
      EntityContainerView flatEntities,
      OrthoTreeQueryBase const& origTree,
      LazyCollisionCache& origCache,
      NodeValue rootOrigNode,
      NodeBox const& rootOrigBox,
      EntityContainerView origEntities,
      TFloatScalar tolerance,
      TCollisionDetector const& detector,
      std::vector<CollisionFlatOrigFrame>& flatOrigStack,
      std::vector<CollisionPairFrame>& pairStack,
      std::vector<std::pair<EntityID, EntityID>>& out) noexcept
    {
      auto const& startFlat = flatCache.flat.nodes[rootFlatIdx];
      if (
        startFlat.subtreeEntityCount == 0 ||
        !AreNodeBoxesOverlappingForCollision(startFlat.box, rootOrigBox, tolerance))
        return;

      auto const stackBase = flatOrigStack.size();
      flatOrigStack.push_back({ rootFlatIdx, rootOrigNode, rootOrigBox });

      auto const shouldDirectLeafTest = [](std::size_t nA, std::size_t nB) noexcept {
        auto const maxLeaf = std::max(nA, nB);
        return maxLeaf <= COLLISION_BUCKET_THRESHOLD ||
               (std::min(nA, nB) <= COLLISION_BUCKET_THRESHOLD && maxLeaf <= COLLISION_FAT_LEAF_CACHE_THRESHOLD);
      };

      while (flatOrigStack.size() > stackBase)
      {
        auto const [fIdx, oNode, oBox] = flatOrigStack.back();
        flatOrigStack.pop_back();

        auto const& fNode = flatCache.flat.nodes[fIdx];
        auto const& oChildren = origTree.Core::GetNodeChildren(oNode);
        bool const fLeaf = fNode.IsLeaf();
        bool const oLeaf = oChildren.empty();

        if (fLeaf && oLeaf)
        {
          auto const& oEntities = origTree.Core::GetNodeEntities(oNode);
          if (!oEntities.empty())
          {
            if (shouldDirectLeafTest(static_cast<std::size_t>(fNode.EntityCount()), oEntities.size()))
            {
              TestCollisionLeafCross<false, SWAP_OUTPUT>(
                flatCache.flat.GetSlice(fNode),
                fNode.box,
                flatEntities,
                std::span<EntityID const>(oEntities.data(), oEntities.size()),
                oBox,
                origEntities,
                tolerance,
                detector,
                out);
            }
            else
            {
              auto const oFlatIdx = origCache.GetOrBuild(origTree, oNode, origEntities);
              CollidePairFlat<false, SWAP_OUTPUT>(
                flatCache.flat, flatEntities, origCache.flat, origEntities, fIdx, oFlatIdx, tolerance, detector, pairStack, out);
            }
          }
        }
        else if (!fLeaf && (oLeaf || FloatGA::GetBoxExtentSum(fNode.box) >= FloatGA::GetBoxExtentSum(oBox)))
        {
          for (auto const cIdx : fNode.GetChildIndices())
          {
            auto const& childF = flatCache.flat.nodes[cIdx];
            if (childF.subtreeEntityCount > 0 && AreNodeBoxesOverlappingForCollision(childF.box, oBox, tolerance))
              flatOrigStack.push_back({ cIdx, oNode, oBox });
          }
        }
        else
        {
          auto const& oEntities = origTree.Core::GetNodeEntities(oNode);
          if (!oEntities.empty())
          {
            if (fLeaf && shouldDirectLeafTest(static_cast<std::size_t>(fNode.EntityCount()), oEntities.size()))
            {
              TestCollisionLeafCross<false, SWAP_OUTPUT>(
                flatCache.flat.GetSlice(fNode),
                fNode.box,
                flatEntities,
                std::span<EntityID const>(oEntities.data(), oEntities.size()),
                oBox,
                origEntities,
                tolerance,
                detector,
                out);
            }
            else
            {
              auto const oFlatIdx = origCache.GetOrBuild(origTree, oNode, origEntities);
              CollidePairFlat<false, SWAP_OUTPUT>(
                flatCache.flat, flatEntities, origCache.flat, origEntities, fIdx, oFlatIdx, tolerance, detector, pairStack, out);
            }
          }

          for (NodeIDCR childID : oChildren)
          {
            auto const childVal = origTree.Core::GetNodeValue(childID);
            auto const childBox = GetCollisionNodeBoxSafe(origTree, childVal);
            if (AreNodeBoxesOverlappingForCollision(fNode.box, childBox, tolerance))
              flatOrigStack.push_back({ fIdx, childVal, childBox });
          }
        }
      }
    }

    template<typename TCollisionDetector>
    static std::vector<std::pair<EntityID, EntityID>> CollideCrossLazy(
      OrthoTreeQueryBase const& leftTree,
      EntityContainerView leftEntities,
      NodeValue rootL,
      NodeBox const& rootBoxL,
      std::size_t leftEntityCount,
      OrthoTreeQueryBase const& rightTree,
      EntityContainerView rightEntities,
      NodeValue rootR,
      NodeBox const& rootBoxR,
      std::size_t rightEntityCount,
      TFloatScalar tolerance,
      TCollisionDetector const& detector) noexcept
    {
      std::vector<std::pair<EntityID, EntityID>> collidedEntities;
      collidedEntities.reserve(std::max<std::size_t>(64, std::min(leftEntityCount, rightEntityCount) / 10));

      LazyCollisionCache cacheL;
      LazyCollisionCache cacheR;

      struct OrigPairFrame
      {
        NodeValue nodeL;
        NodeBox boxL;
        NodeValue nodeR;
        NodeBox boxR;
      };

      std::vector<OrigPairFrame> stack;
      stack.reserve(128);
      stack.push_back({ rootL, rootBoxL, rootR, rootBoxR });

      std::vector<CollisionFlatOrigFrame> flatOrigStack;
      flatOrigStack.reserve(64);

      std::vector<CollisionPairFrame> pairStack;
      pairStack.reserve(128);

      while (!stack.empty())
      {
        auto const [nodeL, boxL, nodeR, boxR] = stack.back();
        stack.pop_back();

        auto const& childrenL = leftTree.Core::GetNodeChildren(nodeL);
        auto const& childrenR = rightTree.Core::GetNodeChildren(nodeR);
        bool const leafL = childrenL.empty();
        bool const leafR = childrenR.empty();

        if (leafL && leafR)
        {
          auto const& eL = leftTree.Core::GetNodeEntities(nodeL);
          auto const& eR = rightTree.Core::GetNodeEntities(nodeR);
          if (!eL.empty() && !eR.empty())
          {
            auto const maxLeaf = std::max(eL.size(), eR.size());
            if (
              maxLeaf <= COLLISION_BUCKET_THRESHOLD ||
              (std::min(eL.size(), eR.size()) <= COLLISION_BUCKET_THRESHOLD && maxLeaf <= COLLISION_FAT_LEAF_CACHE_THRESHOLD))
            {
              TestCollisionLeafCross<false, false>(
                std::span<EntityID const>(eL.data(), eL.size()),
                boxL,
                leftEntities,
                std::span<EntityID const>(eR.data(), eR.size()),
                boxR,
                rightEntities,
                tolerance,
                detector,
                collidedEntities);
            }
            else
            {
              auto const flatL = cacheL.GetOrBuild(leftTree, nodeL, leftEntities);
              auto const flatR = cacheR.GetOrBuild(rightTree, nodeR, rightEntities);
              CollidePairFlat<false, false>(
                cacheL.flat, leftEntities, cacheR.flat, rightEntities, flatL, flatR, tolerance, detector, pairStack, collidedEntities);
            }
          }
        }
        else if (!leafL && (leafR || FloatGA::GetBoxExtentSum(boxL) >= FloatGA::GetBoxExtentSum(boxR)))
        {
          if (!leftTree.Core::IsNodeEntitiesEmpty(nodeL))
          {
            auto const flatL = cacheL.GetOrBuild(leftTree, nodeL, leftEntities);
            CollideFlatVsOriginal<false>(
              cacheL, flatL, leftEntities, rightTree, cacheR, nodeR, boxR, rightEntities, tolerance, detector, flatOrigStack, pairStack, collidedEntities);
          }

          for (NodeIDCR childID : childrenL)
          {
            auto const childVal = leftTree.Core::GetNodeValue(childID);
            auto const childBox = GetCollisionNodeBoxSafe(leftTree, childVal);
            if (AreNodeBoxesOverlappingForCollision(childBox, boxR, tolerance))
              stack.push_back({ childVal, childBox, nodeR, boxR });
          }
        }
        else
        {
          if (!rightTree.Core::IsNodeEntitiesEmpty(nodeR))
          {
            auto const flatR = cacheR.GetOrBuild(rightTree, nodeR, rightEntities);
            CollideFlatVsOriginal<true>(
              cacheR, flatR, rightEntities, leftTree, cacheL, nodeL, boxL, leftEntities, tolerance, detector, flatOrigStack, pairStack, collidedEntities);
          }

          for (NodeIDCR childID : childrenR)
          {
            auto const childVal = rightTree.Core::GetNodeValue(childID);
            auto const childBox = GetCollisionNodeBoxSafe(rightTree, childVal);
            if (AreNodeBoxesOverlappingForCollision(boxL, childBox, tolerance))
              stack.push_back({ nodeL, boxL, childVal, childBox });
          }
        }
      }

      return collidedEntities;
    }

    template<typename TExecMode, typename TWorkExecutor>
    static std::vector<std::pair<EntityID, EntityID>> ExecuteCollisionTasksParallel(
      std::vector<CollisionWorkItem> const& readyTasks, TWorkExecutor const& executeWorkItem, [[maybe_unused]] TExecMode execMode) noexcept
    {
      std::vector<std::pair<EntityID, EntityID>> collidedEntities;
      if (readyTasks.empty())
        return collidedEntities;

      if (readyTasks.size() == 1)
      {
        executeWorkItem(readyTasks[0], collidedEntities);
        return collidedEntities;
      }

      struct TaskState
      {
        CollisionWorkItem work;
        std::vector<std::pair<EntityID, EntityID>> hits;
      };

      std::vector<TaskState> tasks(readyTasks.size());
      for (std::size_t i = 0; i < readyTasks.size(); ++i)
        tasks[i].work = readyTasks[i];

      ORTHOTREE_EXEC_POL_PAR_DEF(epcd);
      std::for_each(ORTHOTREE_EXEC_POL_ADD(epcd) tasks.begin(), tasks.end(), [&](TaskState& task) noexcept { executeWorkItem(task.work, task.hits); });

      std::size_t totalHits = 0;
      for (auto const& task : tasks)
        totalHits += task.hits.size();

      collidedEntities.reserve(totalHits);
      for (auto const& task : tasks)
        collidedEntities.insert(collidedEntities.end(), task.hits.begin(), task.hits.end());

      return collidedEntities;
    }

    static std::vector<CollisionWorkItem> BuildCollisionFrontier(
      FlatCollisionTree const& treeA,
      FlatCollisionTree const& treeB,
      bool isSelfMode,
      TFloatScalar tolerance,
      std::size_t targetTasks) noexcept
    {
      std::priority_queue<CollisionWorkItem> splittable;
      std::vector<CollisionWorkItem> readyTasks;
      readyTasks.reserve(targetTasks * 2);

      constexpr uint64_t LEAF_CROSS_CHUNK_MIN_WORK =
        static_cast<uint64_t>(COLLISION_LARGE_LEAF_CHUNK_SIZE) * static_cast<uint64_t>(COLLISION_LARGE_LEAF_CHUNK_SIZE);

      auto const enqueueSelf = [&](CollisionFlatIndex idx) noexcept {
        auto const& n = treeA.nodes[idx];
        if (n.subtreeEntityCount <= 1)
          return;

        auto const cnt = static_cast<uint64_t>(n.subtreeEntityCount);
        if (n.IsLeaf())
        {
          auto const w = cnt * (cnt - 1) / 2;
          if (n.EntityCount() < COLLISION_LARGE_LEAF_CHUNK_SIZE * 2)
            readyTasks.push_back({ CollisionWorkKind::SelfNode, idx, 0, 0, 0, w });
          else
            splittable.push({ CollisionWorkKind::SelfNode, idx, 0, 0, 0, w });
        }
        else
        {
          auto const logFactor = std::max<uint64_t>(1, static_cast<uint64_t>(std::bit_width(cnt)));
          auto const w = cnt * logFactor;
          splittable.push({ CollisionWorkKind::SelfNode, idx, 0, 0, 0, w });
        }
      };

      auto const enqueuePair = [&](CollisionFlatIndex idxA, CollisionFlatIndex idxB) noexcept {
        auto const& nA = treeA.nodes[idxA];
        auto const& nB = treeB.nodes[idxB];
        if (
          nA.subtreeEntityCount == 0 || nB.subtreeEntityCount == 0 ||
          !AreNodeBoxesOverlappingForCollision(nA.box, nB.box, tolerance))
          return;

        auto const w = static_cast<uint64_t>(nA.subtreeEntityCount) * static_cast<uint64_t>(nB.subtreeEntityCount);
        if (nA.IsLeaf() && nB.IsLeaf() && (w < LEAF_CROSS_CHUNK_MIN_WORK || std::max(nA.EntityCount(), nB.EntityCount()) < 2))
          readyTasks.push_back({ CollisionWorkKind::PairNodes, idxA, idxB, 0, 0, w });
        else
          splittable.push({ CollisionWorkKind::PairNodes, idxA, idxB, 0, 0, w });
      };

      if (isSelfMode)
        enqueueSelf(0);
      else
        enqueuePair(0, 0);

      while (!splittable.empty() && (splittable.size() + readyTasks.size()) < targetTasks)
      {
        auto const item = splittable.top();
        splittable.pop();

        if (item.kind == CollisionWorkKind::SelfNode)
        {
          auto const& node = treeA.nodes[item.idxA];
          if (node.IsLeaf())
          {
            auto const n = node.EntityCount();
            auto const numChunks = std::max<std::size_t>(
              2,
              std::min<std::size_t>(
                targetTasks, (static_cast<std::size_t>(n) + COLLISION_LARGE_LEAF_CHUNK_SIZE - 1) / COLLISION_LARGE_LEAF_CHUNK_SIZE));
            CollisionFlatIndex b = 0;
            for (std::size_t k = 0; k < numChunks && b < n; ++k)
            {
              CollisionFlatIndex e = n;
              if (k + 1 < numChunks)
              {
                auto const remFrac = static_cast<double>(numChunks - 1 - k) / static_cast<double>(numChunks);
                auto const approxEnd = static_cast<std::size_t>(std::llround(static_cast<double>(n) * (1.0 - std::sqrt(remFrac))));
                e = static_cast<CollisionFlatIndex>(std::clamp<std::size_t>(approxEnd, static_cast<std::size_t>(b) + 1, static_cast<std::size_t>(n)));
              }
              auto const rows = static_cast<uint64_t>(e - b);
              auto const w = rows * (static_cast<uint64_t>(n) - 1 - static_cast<uint64_t>(b)) - rows * (rows - 1) / 2;
              readyTasks.push_back({ CollisionWorkKind::LeafSelfChunk, item.idxA, 0, b, e, w });
              b = e;
            }
          }
          else
          {
            for (auto const cIdx : node.GetChildIndices())
              enqueueSelf(cIdx);

            if (node.hasOwnChild)
            {
              auto const ownIdx = node.GetOwnChildIndex();
              for (auto const cIdx : node.GetOrigChildIndices())
                enqueuePair(ownIdx, cIdx);
            }

            if (node.canChildrenOverlap)
            {
              for (uint32_t i = 0; i < node.origChildCount; ++i)
                for (uint32_t j = i + 1; j < node.origChildCount; ++j)
                  enqueuePair(node.GetChildIndex(i), node.GetChildIndex(j));
            }
          }
        }
        else
        {
          auto const& nodeA = treeA.nodes[item.idxA];
          auto const& nodeB = treeB.nodes[item.idxB];
          bool const leafA = nodeA.IsLeaf();
          bool const leafB = nodeB.IsLeaf();

          if (leafA && leafB)
          {
            auto const nA = nodeA.EntityCount();
            auto const nB = nodeB.EntityCount();
            bool const chunkA = (nA >= nB);
            auto const bigN = chunkA ? nA : nB;
            auto const smallN = chunkA ? nB : nA;
            auto const kind = chunkA ? CollisionWorkKind::LeafCrossChunkA : CollisionWorkKind::LeafCrossChunkB;
            auto const numChunks = std::max<std::size_t>(
              2,
              std::min<std::size_t>(
                targetTasks, (static_cast<std::size_t>(bigN) + COLLISION_LARGE_LEAF_CHUNK_SIZE - 1) / COLLISION_LARGE_LEAF_CHUNK_SIZE));
            auto const stride = static_cast<CollisionFlatIndex>((static_cast<std::size_t>(bigN) + numChunks - 1) / numChunks);
            for (CollisionFlatIndex b = 0; b < bigN;)
            {
              auto const e = (bigN - b <= stride) ? bigN : static_cast<CollisionFlatIndex>(b + stride);
              auto const w = static_cast<uint64_t>(e - b) * static_cast<uint64_t>(smallN);
              readyTasks.push_back({ kind, item.idxA, item.idxB, b, e, w });
              b = e;
            }
          }
          else if (!leafA && (leafB || ShouldSplitCollisionA(nodeA, nodeB)))
          {
            for (auto const cIdx : nodeA.GetChildIndices())
              enqueuePair(cIdx, item.idxB);
          }
          else
          {
            for (auto const cIdx : nodeB.GetChildIndices())
              enqueuePair(item.idxA, cIdx);
          }
        }
      }

      while (!splittable.empty())
      {
        readyTasks.push_back(splittable.top());
        splittable.pop();
      }

      std::stable_sort(
        readyTasks.begin(), readyTasks.end(), [](CollisionWorkItem const& a, CollisionWorkItem const& b) noexcept { return a.weight > b.weight; });

      return readyTasks;
    }

    template<typename TExecMode, typename TCollisionDetector>
    static std::vector<std::pair<EntityID, EntityID>> CollideSelfImpl(
      OrthoTreeQueryBase const& tree,
      EntityContainerView entities,
      TFloatScalar tolerance,
      TCollisionDetector const& detector,
      [[maybe_unused]] TExecMode execMode) noexcept
    {
      if (tree.Core::GetNodeCount() == 0 || EA::GetEntityCount(entities) <= 1)
        return {};

      auto const flatTree = BuildFlatCollisionTree(tree, entities, tolerance, execMode);
      if (flatTree.nodes.empty() || flatTree.nodes[0].subtreeEntityCount <= 1)
        return {};

      if constexpr (std::is_same_v<TExecMode, ExecutionTags::Parallel>)
      {
        auto const hwThreads = detail::GetParallelWorkerCount();
        if (hwThreads > 1 && flatTree.nodes[0].subtreeEntityCount >= COLLISION_PARALLEL_MIN_ENTITIES)
        {
          auto const targetTasks = std::max<std::size_t>(16, static_cast<std::size_t>(hwThreads) * 8);
          auto const readyTasks = BuildCollisionFrontier(flatTree, flatTree, true, tolerance, targetTasks);
          return ExecuteCollisionTasksParallel(
            readyTasks,
            [&](CollisionWorkItem const& w, std::vector<std::pair<EntityID, EntityID>>& hits) noexcept {
              if (w.kind == CollisionWorkKind::LeafSelfChunk)
              {
                TestCollisionLeafSelf(
                  flatTree.GetSlice(flatTree.nodes[w.idxA]),
                  entities,
                  tolerance,
                  detector,
                  hits,
                  static_cast<std::size_t>(w.chunkBegin),
                  static_cast<std::size_t>(w.chunkEnd));
              }
              else if (w.kind == CollisionWorkKind::LeafCrossChunkA)
              {
                auto const& nodeA = flatTree.nodes[w.idxA];
                auto const& nodeB = flatTree.nodes[w.idxB];
                TestCollisionLeafCross<true, false>(
                  flatTree.GetSlice(nodeA).subspan(static_cast<std::size_t>(w.chunkBegin), static_cast<std::size_t>(w.chunkEnd - w.chunkBegin)),
                  nodeA.box,
                  entities,
                  flatTree.GetSlice(nodeB),
                  nodeB.box,
                  entities,
                  tolerance,
                  detector,
                  hits);
              }
              else if (w.kind == CollisionWorkKind::LeafCrossChunkB)
              {
                auto const& nodeA = flatTree.nodes[w.idxA];
                auto const& nodeB = flatTree.nodes[w.idxB];
                TestCollisionLeafCross<true, false>(
                  flatTree.GetSlice(nodeA),
                  nodeA.box,
                  entities,
                  flatTree.GetSlice(nodeB).subspan(static_cast<std::size_t>(w.chunkBegin), static_cast<std::size_t>(w.chunkEnd - w.chunkBegin)),
                  nodeB.box,
                  entities,
                  tolerance,
                  detector,
                  hits);
              }
              else if (w.kind == CollisionWorkKind::SelfNode)
              {
                std::vector<CollisionFlatIndex> selfStack;
                selfStack.reserve(64);
                std::vector<CollisionPairFrame> pairStack;
                pairStack.reserve(64);
                CollideSelfFlat(flatTree, entities, w.idxA, tolerance, detector, selfStack, pairStack, hits);
              }
              else
              {
                std::vector<CollisionPairFrame> pairStack;
                pairStack.reserve(64);
                CollidePairFlat<true, false>(flatTree, entities, flatTree, entities, w.idxA, w.idxB, tolerance, detector, pairStack, hits);
              }
            },
            execMode);
        }
      }

      std::vector<std::pair<EntityID, EntityID>> collidedEntities;
      collidedEntities.reserve(std::max<std::size_t>(64, static_cast<std::size_t>(flatTree.nodes[0].subtreeEntityCount) / 10));
      std::vector<CollisionFlatIndex> selfStack;
      selfStack.reserve(128);
      std::vector<CollisionPairFrame> pairStack;
      pairStack.reserve(128);
      CollideSelfFlat(flatTree, entities, 0, tolerance, detector, selfStack, pairStack, collidedEntities);
      return collidedEntities;
    }

    template<typename TExecMode, typename TCollisionDetector>
    static std::vector<std::pair<EntityID, EntityID>> CollideCrossImpl(
      OrthoTreeQueryBase const& leftTree,
      EntityContainerView leftEntities,
      OrthoTreeQueryBase const& rightTree,
      EntityContainerView rightEntities,
      TFloatScalar tolerance,
      TCollisionDetector const& detector,
      [[maybe_unused]] TExecMode execMode) noexcept
    {
      auto const leftEntityCount = EA::GetEntityCount(leftEntities);
      auto const rightEntityCount = EA::GetEntityCount(rightEntities);
      if (leftTree.Core::GetNodeCount() == 0 || rightTree.Core::GetNodeCount() == 0 || leftEntityCount == 0 || rightEntityCount == 0)
        return {};

      auto const rootL = leftTree.Core::GetRootNodeValue();
      auto const rootR = rightTree.Core::GetRootNodeValue();
      auto const rootBoxL = GetCollisionRootBoxSafe(leftTree, rootL, leftEntities);
      auto const rootBoxR = GetCollisionRootBoxSafe(rightTree, rootR, rightEntities);
      if (!AreNodeBoxesOverlappingForCollision(rootBoxL, rootBoxR, tolerance))
        return {};

      if constexpr (std::is_same_v<TExecMode, ExecutionTags::Parallel>)
      {
        auto const hwThreads = detail::GetParallelWorkerCount();
        if (hwThreads > 1 && std::min(leftEntityCount, rightEntityCount) >= COLLISION_PARALLEL_MIN_ENTITIES / 2)
        {
          // Quick overlap probe so sparse/tiny-overlap trees stay lazy instead of flattening both full trees
          struct ProbeFrame
          {
            NodeValue nodeL;
            NodeBox boxL;
            NodeValue nodeR;
            NodeBox boxR;
          };
          std::queue<ProbeFrame> probeQ;
          probeQ.push({ rootL, rootBoxL, rootR, rootBoxR });
          std::size_t leafHits = 0;
          std::size_t steps = 0;
          bool hasFatNodeOverlap = false;
          auto const minParallelFrontier = std::clamp<std::size_t>(static_cast<std::size_t>(hwThreads), 2, 16);
          auto const maxProbeSteps = std::max<std::size_t>(24, minParallelFrontier * 3);
          while (!probeQ.empty() && probeQ.size() < minParallelFrontier * 2 && steps < maxProbeSteps)
          {
            auto const cur = probeQ.front();
            probeQ.pop();
            ++steps;

            if (
              leftTree.Core::GetNodeEntities(cur.nodeL).size() > COLLISION_FAT_LEAF_CACHE_THRESHOLD ||
              rightTree.Core::GetNodeEntities(cur.nodeR).size() > COLLISION_FAT_LEAF_CACHE_THRESHOLD)
            {
              hasFatNodeOverlap = true;
              break;
            }

            auto const& chL = leftTree.Core::GetNodeChildren(cur.nodeL);
            auto const& chR = rightTree.Core::GetNodeChildren(cur.nodeR);
            bool const lLeaf = chL.empty();
            bool const rLeaf = chR.empty();
            if (lLeaf && rLeaf)
            {
              ++leafHits;
              continue;
            }
            if (!lLeaf && (rLeaf || FloatGA::GetBoxExtentSum(cur.boxL) >= FloatGA::GetBoxExtentSum(cur.boxR)))
            {
              for (NodeIDCR cid : chL)
              {
                auto const cv = leftTree.Core::GetNodeValue(cid);
                auto const cb = GetCollisionNodeBoxSafe(leftTree, cv);
                if (AreNodeBoxesOverlappingForCollision(cb, cur.boxR, tolerance))
                  probeQ.push({ cv, cb, cur.nodeR, cur.boxR });
              }
            }
            else
            {
              for (NodeIDCR cid : chR)
              {
                auto const cv = rightTree.Core::GetNodeValue(cid);
                auto const cb = GetCollisionNodeBoxSafe(rightTree, cv);
                if (AreNodeBoxesOverlappingForCollision(cur.boxL, cb, tolerance))
                  probeQ.push({ cur.nodeL, cur.boxL, cv, cb });
              }
            }
          }

          if (hasFatNodeOverlap || probeQ.size() + leafHits >= minParallelFrontier)
          {
            auto const flatL = BuildFlatCollisionTree(leftTree, leftEntities, tolerance, execMode);
            auto const flatR = BuildFlatCollisionTree(rightTree, rightEntities, tolerance, execMode);
            if (flatL.nodes.empty() || flatR.nodes.empty() || flatL.nodes[0].subtreeEntityCount == 0 || flatR.nodes[0].subtreeEntityCount == 0)
              return {};
            if (!AreNodeBoxesOverlappingForCollision(flatL.nodes[0].box, flatR.nodes[0].box, tolerance))
              return {};

            auto const targetTasks = std::max<std::size_t>(16, static_cast<std::size_t>(hwThreads) * 8);
            auto const readyTasks = BuildCollisionFrontier(flatL, flatR, false, tolerance, targetTasks);
            return ExecuteCollisionTasksParallel(
              readyTasks,
              [&](CollisionWorkItem const& w, std::vector<std::pair<EntityID, EntityID>>& hits) noexcept {
                if (w.kind == CollisionWorkKind::LeafCrossChunkA)
                {
                  auto const& nodeA = flatL.nodes[w.idxA];
                  auto const& nodeB = flatR.nodes[w.idxB];
                  TestCollisionLeafCross<false, false>(
                    flatL.GetSlice(nodeA).subspan(static_cast<std::size_t>(w.chunkBegin), static_cast<std::size_t>(w.chunkEnd - w.chunkBegin)),
                    nodeA.box,
                    leftEntities,
                    flatR.GetSlice(nodeB),
                    nodeB.box,
                    rightEntities,
                    tolerance,
                    detector,
                    hits);
                }
                else if (w.kind == CollisionWorkKind::LeafCrossChunkB)
                {
                  auto const& nodeA = flatL.nodes[w.idxA];
                  auto const& nodeB = flatR.nodes[w.idxB];
                  TestCollisionLeafCross<false, false>(
                    flatL.GetSlice(nodeA),
                    nodeA.box,
                    leftEntities,
                    flatR.GetSlice(nodeB).subspan(static_cast<std::size_t>(w.chunkBegin), static_cast<std::size_t>(w.chunkEnd - w.chunkBegin)),
                    nodeB.box,
                    rightEntities,
                    tolerance,
                    detector,
                    hits);
                }
                else
                {
                  std::vector<CollisionPairFrame> pairStack;
                  pairStack.reserve(64);
                  CollidePairFlat<false, false>(flatL, leftEntities, flatR, rightEntities, w.idxA, w.idxB, tolerance, detector, pairStack, hits);
                }
              },
              execMode);
          }
        }
      }

      return CollideCrossLazy(
        leftTree, leftEntities, rootL, rootBoxL, leftEntityCount, rightTree, rightEntities, rootR, rootBoxR, rightEntityCount, tolerance, detector);
    }

  public:
    // Collision detection: Returns all overlapping entities from the source trees.
    template<typename TExecMode = SeqExec, typename TCollisionDetector = std::optional<FCollisionDetector>>
      requires(IS_EXEC_MODE_V<TExecMode> && IS_COLLISION_DETECTOR_ARG_V<TCollisionDetector>)
    static std::vector<std::pair<EntityID, EntityID>> CollisionDetection(
      OrthoTreeQueryBase const& leftTree,
      EntityContainerView leftEntities,
      OrthoTreeQueryBase const& rightTree,
      EntityContainerView rightEntities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TCollisionDetector const& collisionDetector = std::nullopt,
      TExecMode execMode = {}) noexcept
    {
      return DispatchCollisionDetector(collisionDetector, [&](auto const& unwrappedDetector) noexcept {
        return CollideCrossImpl(leftTree, leftEntities, rightTree, rightEntities, tolerance, unwrappedDetector, execMode);
      });
    }

    // Collision detection between source trees with explicit execution mode
    template<typename TExecMode>
      requires(IS_EXEC_MODE_V<TExecMode>)
    static std::vector<std::pair<EntityID, EntityID>> CollisionDetection(
      OrthoTreeQueryBase const& leftTree,
      EntityContainerView leftEntities,
      OrthoTreeQueryBase const& rightTree,
      EntityContainerView rightEntities,
      TFloatScalar tolerance,
      TExecMode execMode) noexcept
    {
      return CollideCrossImpl(leftTree, leftEntities, rightTree, rightEntities, tolerance, std::monostate{}, execMode);
    }

    // Collision detection: Returns all overlapping entities from the source trees.
    template<typename TExecMode = SeqExec, typename TCollisionDetector = std::optional<FCollisionDetector>>
      requires(IS_EXEC_MODE_V<TExecMode> && IS_COLLISION_DETECTOR_ARG_V<TCollisionDetector>)
    std::vector<std::pair<EntityID, EntityID>> CollisionDetection(
      EntityContainerView const& boxes,
      OrthoTreeQueryBase const& otherTree,
      EntityContainerView const& otherBoxes,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TCollisionDetector const& collisionDetector = std::nullopt,
      TExecMode execMode = {}) const noexcept
    {
      return CollisionDetection<TExecMode>(*this, boxes, otherTree, otherBoxes, tolerance, collisionDetector, execMode);
    }

    // Collision detection with another tree with explicit execution mode
    template<typename TExecMode>
      requires(IS_EXEC_MODE_V<TExecMode>)
    std::vector<std::pair<EntityID, EntityID>> CollisionDetection(
      EntityContainerView const& boxes,
      OrthoTreeQueryBase const& otherTree,
      EntityContainerView const& otherBoxes,
      TFloatScalar tolerance,
      TExecMode execMode) const noexcept
    {
      return CollisionDetection<TExecMode>(*this, boxes, otherTree, otherBoxes, tolerance, std::monostate{}, execMode);
    }

  private:
    // Collision detection between the stored entities
    template<typename TExecMode = SeqExec, typename TCollisionDetector = std::monostate>
    std::vector<std::pair<EntityID, EntityID>> CollectCollidedEntities(
      EntityContainerView entities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TCollisionDetector const& collisionDetector = {},
      TExecMode execMode = {}) const noexcept
    {
      static_assert(IS_EXEC_MODE_V<TExecMode>, "Invalid execution tag!");
      return DispatchCollisionDetector(collisionDetector, [&](auto const& unwrappedDetector) noexcept {
        return CollideSelfImpl(*this, entities, tolerance, unwrappedDetector, execMode);
      });
    }

  public:
    // Collision detection between the stored entities
    template<typename TExecMode = SeqExec>
      requires(IS_EXEC_MODE_V<TExecMode>)
    std::vector<std::pair<EntityID, EntityID>> CollisionDetection(
      EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE, TExecMode execMode = {}) const noexcept
    {
      return CollectCollidedEntities(entities, tolerance, std::monostate{}, execMode);
    }

    // Collision detection between the stored entities with custom collision detector
    template<typename TExecMode = SeqExec, typename TCollisionDetector = FCollisionDetector>
      requires(IS_EXEC_MODE_V<TExecMode> && IS_COLLISION_DETECTOR_ARG_V<TCollisionDetector>)
    std::vector<std::pair<EntityID, EntityID>> CollisionDetection(
      EntityContainerView entities,
      TCollisionDetector&& collisionDetector,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TExecMode execMode = {}) const noexcept
    {
      return CollectCollidedEntities(entities, tolerance, collisionDetector, execMode);
    }

  public:
    // Get all entities that are intersected by the ray in order
    //
    // Accepted entityDistanceFn signatures:
    // * bool(EntityID)
    // * bool(EntityID, TVector rayBasePoint, TVector rayHeading)
    // * bool(Entity)
    // * bool(Entity, TVector rayBasePoint, TVector rayHeading)
    // * std::optional<TFloatScalar>(EntityID)
    // * std::optional<TFloatScalar>(EntityID, TVector rayBasePoint, TVector rayHeading)
    // * std::optional<TFloatScalar>(Entity)
    // * std::optional<TFloatScalar>(Entity, TVector rayBasePoint, TVector rayHeading)
    template<bool SHOULD_SORT_ENTITIES_BY_DISTANCE = true, typename TEntityRayHitTester = std::monostate>
    std::vector<EntityID> RayIntersectedAll(
      TVector const& rayBasePoint,
      TVector const& rayHeading,
      EntityContainerView entities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TFloatScalar toleranceIncrement = {},
      TScalar maxExaminationDistance = std::numeric_limits<TScalar>::max(),
      TEntityRayHitTester&& entityRayHitTester = {}) const noexcept
    {
      assert(
        toleranceIncrement <= std::max<TFloatScalar>(tolerance * 10, TFloatScalar(0.1)) &&
        "toleranceIncrement seems to be large. Probably maxExaminationDistance is used.");

      if (Core::GetNodeCount() == 0 || maxExaminationDistance < TScalar(0))
        return {};
      if constexpr (std::is_floating_point_v<TScalar>)
      {
        if (detail::isnan(maxExaminationDistance))
          return {};
      }

      const auto rayHitTester = FloatGA::RayHitTester::Make(
        detail::ConvertPoint<FloatGA, GA>(rayBasePoint), detail::ConvertPoint<FloatGA, GA>(rayHeading), tolerance, toleranceIncrement);
      if (!rayHitTester)
        return {};

      auto const maxExaminationDistanceF = maxExaminationDistance == std::numeric_limits<TScalar>::max()
                                           ? std::numeric_limits<TFloatScalar>::max()
                                           : static_cast<TFloatScalar>(maxExaminationDistance);

      struct ItemDistance
      {
        TFloatScalar distance;
        auto operator<=>(ItemDistance const& rhs) const = default;
      };

      struct EntityDistance : ItemDistance
      {
        EntityID entityID;
        auto operator<=>(EntityDistance const& rhs) const { return ItemDistance::operator<=>(rhs); }
      };

      using EntityDistanceContainer = std::conditional_t<SHOULD_SORT_ENTITIES_BY_DISTANCE, std::vector<EntityDistance>, std::vector<EntityID>>;

      auto foundEntities = EntityDistanceContainer{};
      foundEntities.reserve(20);

      TraverseNodesDepthFirst([&, this](auto const nodeValue) {
        auto const nodeHit = rayHitTester->Hit(Core::GetNodeMinPoint(nodeValue), Core::GetNodeSize(nodeValue));
        if (!nodeHit || nodeHit->enterDistance > maxExaminationDistanceF)
          return TraverseControl::SkipChildren;

        for (auto const entityID : Core::GetNodeEntities(nodeValue))
        {
          auto const& entityGeom = EA::GetGeometry(entities, entityID);
          auto const entityDistance = [&]() noexcept {
            if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
              return rayHitTester->Hit(detail::ConvertPoint<FloatGA, GA>(entityGeom));
            else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
              return rayHitTester->Hit(detail::ConvertBox<FloatGA, GA>(entityGeom));
            else
              static_assert(sizeof(EA) == 0, "Unsupported geometry type!");
          }();
          if (!entityDistance)
            continue;

          if (entityDistance->enterDistance > maxExaminationDistanceF)
            continue;

          auto closestEntityDistance = entityDistance->enterDistance;
          if constexpr (!std::is_same_v<std::monostate, TEntityRayHitTester>)
          {
            auto result = TestEntity(entityRayHitTester, entityID, entities, rayBasePoint, rayHeading);
            if (!result)
              continue;

            if constexpr (SHOULD_SORT_ENTITIES_BY_DISTANCE && detail::IsStdOptionalV<decltype(result)>)
            {
              closestEntityDistance = *result;
            }
          }

          if constexpr (SHOULD_SORT_ENTITIES_BY_DISTANCE)
            detail::insert(foundEntities, EntityDistance{ { closestEntityDistance }, entityID });
          else
            detail::insert(foundEntities, entityID);
        }

        return TraverseControl::Continue;
      });

      if constexpr (!SHOULD_SORT_ENTITIES_BY_DISTANCE)
      {
        return foundEntities;
      }
      else
      {
        std::ranges::stable_sort(foundEntities);

        auto foundEntityIDs = std::vector<EntityID>(foundEntities.size());
        std::ranges::transform(foundEntities, foundEntityIDs.begin(), [](auto const& entityDistance) { return entityDistance.entityID; });
        return foundEntityIDs;
      }
    }

    // Get all entities which are intersected by the ray in order
    template<bool SHOULD_SORT_ENTITIES_BY_DISTANCE = true, typename TEntityRayHitTester = std::monostate>
    std::vector<EntityID> RayIntersectedAll(
      TRay const& ray,
      EntityContainerView entities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TFloatScalar toleranceIncrement = {},
      TScalar maxExaminationDistance = std::numeric_limits<TScalar>::max(),
      TEntityRayHitTester&& entityRayHitTester = {}) const noexcept
    {
      return RayIntersectedAll<SHOULD_SORT_ENTITIES_BY_DISTANCE>(
        GA::GetRayOrigin(ray),
        GA::GetRayDirection(ray),
        entities,
        tolerance,
        toleranceIncrement,
        maxExaminationDistance,
        std::forward<TEntityRayHitTester>(entityRayHitTester));
    }

    // Get first entities that hit by the ray
    //
    // Accepted entityDistanceFn signatures:
    // * bool(EntityID)
    // * bool(EntityID, TVector rayBasePoint, TVector rayHeading)
    // * bool(Entity)
    // * bool(Entity, TVector rayBasePoint, TVector rayHeading)
    // * std::optional<TFloatScalar>(EntityID)
    // * std::optional<TFloatScalar>(EntityID, TVector rayBasePoint, TVector rayHeading)
    // * std::optional<TFloatScalar>(Entity)
    // * std::optional<TFloatScalar>(Entity, TVector rayBasePoint, TVector rayHeading)
    template<typename TEntityRayHitTester = std::monostate>
    std::vector<EntityID> RayIntersectedFirst(
      TVector const& rayBasePoint,
      TVector const& rayHeading,
      EntityContainerView entities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TFloatScalar toleranceIncrement = {},
      TScalar maxDistance = std::numeric_limits<TScalar>::max(),
      TEntityRayHitTester&& entityRayHitTester = {}) const noexcept
    {
      if (Core::GetNodeCount() == 0 || maxDistance < TScalar(0))
        return {};
      if constexpr (std::is_floating_point_v<TScalar>)
      {
        if (detail::isnan(maxDistance))
          return {};
      }

      const auto rayHitTester = FloatGA::RayHitTester::Make(
        detail::ConvertPoint<FloatGA, GA>(rayBasePoint), detail::ConvertPoint<FloatGA, GA>(rayHeading), tolerance, toleranceIncrement);
      if (!rayHitTester)
        return {};

      struct Candidate
      {
        EntityID entityID;
        TFloatScalar enterDistance;

        constexpr auto operator<=>(Candidate const& other) const noexcept { return enterDistance <=> other.enterDistance; }
      };

      const auto appliedTolerance = tolerance == 0 ? std::numeric_limits<TFloatScalar>::epsilon() : tolerance;

      // max-heap by enterDistance (largest enterDistance at top)
      auto maxDistanceHeap = std::priority_queue<Candidate, std::vector<Candidate>>{};
      auto maxExaminationDistance = maxDistance == std::numeric_limits<TScalar>::max()
                                    ? std::numeric_limits<TFloatScalar>::max()
                                    : static_cast<TFloatScalar>(maxDistance);
      TraverseNodesByPriority(
        [&, this, rayHitTester = *rayHitTester](auto const nodeValue, TFloatScalar nodeEnterDistance) {
          if (nodeEnterDistance > maxExaminationDistance)
            return TraverseControl::Terminate;

          for (auto const entityID : Core::GetNodeEntities(nodeValue))
          {
            auto const& entityGeom = EA::GetGeometry(entities, entityID);
            auto pickDomain = [&]() noexcept {
              if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
                return rayHitTester.Hit(detail::ConvertPoint<FloatGA, GA>(entityGeom));
              else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
                return rayHitTester.Hit(detail::ConvertBox<FloatGA, GA>(entityGeom));
              else
                static_assert(sizeof(EA) == 0, "Unsupported geometry type!");
            }();
            if (!pickDomain)
              continue;

            if (pickDomain->enterDistance > maxExaminationDistance)
              continue;

            // furthest possible hit distance
            auto& [closestHitDistance, furthestPossibleHitDistance] = *pickDomain;
            if constexpr (!std::is_same_v<std::monostate, TEntityRayHitTester>)
            {
              auto result = TestEntity(entityRayHitTester, entityID, entities, rayBasePoint, rayHeading);
              if (!result)
                continue;

              if constexpr (detail::IsStdOptionalV<decltype(result)>)
              {
                assert(*result <= furthestPossibleHitDistance && "entityRayHitTester returned out of box result.");
                assert(*result >= closestHitDistance && "entityRayHitTester returned out of box result.");
                closestHitDistance = furthestPossibleHitDistance = *result;
              }
            }

            // push candidate
            maxDistanceHeap.push(Candidate{ entityID, closestHitDistance });

            // update bestExitDistance if this entity's exit is closer
            if (furthestPossibleHitDistance >= maxExaminationDistance)
              continue;

            maxExaminationDistance = (TFloatScalar(1) + toleranceIncrement) * furthestPossibleHitDistance + appliedTolerance;

            // drop any candidates whose enterDistance > new maxExaminationDistance
            while (!maxDistanceHeap.empty() && maxDistanceHeap.top().enterDistance > maxExaminationDistance)
              maxDistanceHeap.pop();
          }

          return TraverseControl::Continue;
        },
        [&, this, rayHitTester = *rayHitTester](auto const nodeValue) -> std::optional<TFloatScalar> {
          auto result = rayHitTester.Hit(Core::GetNodeMinPoint(nodeValue), Core::GetNodeSize(nodeValue));
          if (!result)
            return std::nullopt;

          return result->enterDistance;
        });

      // Max-heap pops yield candidates in descending enter-distance order (preserved for API compatibility).
      std::vector<EntityID> resultEntityIDs;
      resultEntityIDs.reserve(maxDistanceHeap.size());
      for (; !maxDistanceHeap.empty(); maxDistanceHeap.pop())
        resultEntityIDs.push_back(maxDistanceHeap.top().entityID);

      return resultEntityIDs;
    }

    // Get first entities that hit by the ray
    //
    // Accepted entityDistanceFn signatures:
    // * bool(EntityID)
    // * bool(EntityID, TVector)
    // * bool(Entity)
    // * bool(Entity, TVector)
    // * std::optional<TScalar>(EntityID)
    // * std::optional<TScalar>(EntityID, TVector)
    // * std::optional<TScalar>(Entity)
    // * std::optional<TScalar>(Entity, TVector)
    template<typename TEntityRayHitTester = std::monostate>
    std::vector<EntityID> RayIntersectedFirst(
      TRay const& ray,
      EntityContainerView entities,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TFloatScalar toleranceIncrement = {},
      TScalar maxDistance = std::numeric_limits<TScalar>::max(),
      TEntityRayHitTester&& entityHitTester = {}) const noexcept
    {
      return RayIntersectedFirst(
        GA::GetRayOrigin(ray), GA::GetRayDirection(ray), entities, tolerance, toleranceIncrement, maxDistance, std::forward<TEntityRayHitTester>(entityHitTester));
    }

    // Compare tree equality
    template<typename TOtherCore>
    bool IsEqualTo(OrthoTreeQueryBase<TOtherCore> const& otherTree, TFloatScalar tolerance = GA::BASE_TOLERANCE) const noexcept
    {
      if (Core::GetMaxDepthID() != otherTree.GetMaxDepthID() || Core::GetMaxElementNum() != otherTree.GetMaxElementNum())
        return false;

      if (Core::GetNodeCount() != otherTree.GetNodeCount())
        return false;

      if (Core::GetNodeCount() == 0)
        return true;

      return AreNodesEqual(otherTree, Core::GetRootNodeID(), otherTree.GetRootNodeID(), tolerance);
    }

  private:
    template<typename TOtherCore>
    bool AreNodesEqual(OrthoTreeQueryBase<TOtherCore> const& otherTree, NodeID keyL, typename TOtherCore::NodeID keyR, TFloatScalar tolerance) const noexcept
    {
      auto const nodeL = Core::GetNodeValue(keyL);
      auto const nodeR = otherTree.GetNodeValue(keyR);

      // 1. Entities Check
      auto const entitiesL = Core::GetNodeEntities(nodeL);
      auto const entitiesR = otherTree.GetNodeEntities(nodeR);
      if (entitiesL.size() != entitiesR.size())
        return false;

      if (entitiesL.size() > 0)
      {
        auto setL = std::vector<EntityID>(entitiesL.begin(), entitiesL.end());
        auto setR = std::vector<typename TOtherCore::EntityID>(entitiesR.begin(), entitiesR.end());
        std::sort(setL.begin(), setL.end());
        std::sort(setR.begin(), setR.end());
        for (size_t i = 0; i < setL.size(); ++i)
          if (setL[i] != setR[i])
            return false;
      }

      // 2. Geometry Check: node boxes must be equal (not just overlapping)
      using OtherFloatGA = typename TOtherCore::FloatGA;
      auto const boxL = Core::GetNodeBox(nodeL);
      auto const boxR = otherTree.TOtherCore::GetNodeBox(nodeR);
      auto const areBoxesEqualWithinTol = [tolerance](auto const& bL, auto const& bR) noexcept {
        for (dim_t d = 0; d < GA::DIMENSION_NO; ++d)
        {
          if (
            std::abs(FloatGA::GetBoxMinC(bL, d) - static_cast<TFloatScalar>(OtherFloatGA::GetBoxMinC(bR, d))) > tolerance ||
            std::abs(FloatGA::GetBoxMaxC(bL, d) - static_cast<TFloatScalar>(OtherFloatGA::GetBoxMaxC(bR, d))) > tolerance)
            return false;
        }
        return true;
      };
      if (!areBoxesEqualWithinTol(boxL, boxR))
        return false;

      // 3. Children Check: pair children by bounding box + subtree isomorphism (bitshift-free for 1D-63D, safe under MBR/BVH)
      auto const& childrenL = Core::GetNodeChildren(nodeL);
      auto const& childrenR = otherTree.TOtherCore::GetNodeChildren(nodeR);
      if (childrenL.size() != childrenR.size())
        return false;

      auto const childCount = static_cast<std::size_t>(childrenL.size());
      if (childCount == 0)
        return true;

      struct ChildInfoL
      {
        NodeID id;
        NodeBox box;
        std::size_t entityCount;
        std::size_t subChildCount;
      };
      struct ChildInfoR
      {
        typename TOtherCore::NodeID id;
        typename OtherFloatGA::Box box;
        std::size_t entityCount;
        std::size_t subChildCount;
      };

      std::vector<ChildInfoL> infoL;
      infoL.reserve(childCount);
      for (auto const cid : childrenL)
      {
        auto const cnode = Core::GetNodeValue(cid);
        infoL.push_back({ cid, Core::GetNodeBox(cnode), Core::GetNodeEntities(cnode).size(), Core::GetNodeChildren(cnode).size() });
      }

      std::vector<ChildInfoR> infoR;
      infoR.reserve(childCount);
      for (auto const cid : childrenR)
      {
        auto const cnode = otherTree.TOtherCore::GetNodeValue(cid);
        infoR.push_back(
          { cid, otherTree.TOtherCore::GetNodeBox(cnode), otherTree.GetNodeEntities(cnode).size(), otherTree.TOtherCore::GetNodeChildren(cnode).size() });
      }

      std::vector<bool> usedR(childCount, false);
      auto matchChild = [&](auto& self, std::size_t idxL) noexcept -> bool {
        if (idxL == childCount)
          return true;

        auto const& cL = infoL[idxL];
        for (std::size_t idxR = 0; idxR < childCount; ++idxR)
        {
          if (usedR[idxR])
            continue;

          auto const& cR = infoR[idxR];
          if (cL.entityCount != cR.entityCount || cL.subChildCount != cR.subChildCount)
            continue;
          if (!areBoxesEqualWithinTol(cL.box, cR.box))
            continue;
          if (!AreNodesEqual(otherTree, cL.id, cR.id, tolerance))
            continue;

          usedR[idxR] = true;
          if (self(self, idxL + 1))
            return true;
          usedR[idxR] = false;
        }
        return false;
      };

      return matchChild(matchChild, 0);
    }
  };

} // namespace OrthoTree
