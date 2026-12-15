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

#include "configuration.h"
#include "ot_base.h"
#include "types.h"


#include "../detail/partitioning.h"
#include "../detail/sequence_view.h"
#include "../detail/si_mortongrid.h"
#include "../detail/zip_view.h"

#include <algorithm>
#include <bit>
#include <cassert>
#include <limits>
#include <optional>
#include <queue>
#include <span>
#include <utility>
#include <variant>
#include <vector>


namespace OrthoTree
{
  // Non-owning ortho-tree with compact SoA storage for not changing datasets.
  template<typename TEntityAdapter, typename TGeometryAdapter, typename TConfiguration>
  class StaticLinearOrthoTreeCore : public OrthoTreeCoreBase<TEntityAdapter, TGeometryAdapter, TConfiguration>
  {
  public:
    using Base = OrthoTreeCoreBase<TEntityAdapter, TGeometryAdapter, TConfiguration>;
    ORTHOTREE_DEPENDENT_TYPES(Base);

  public:
    using SI = typename Base::SI;

    using NodeID = uint32_t;
    using NodeIDCR = NodeID;

    using NodeValue = NodeID;

  private:
    static_assert(GA::DIMENSION_NO <= 16);
    static_assert(SI::IS_LINEAR_TREE);

  private:
    using MGSI = typename detail::MortonGridSpaceIndexing<GA, CONFIG::ALLOW_OUT_OF_SPACE_INSERTION, CONFIG::LOOSE_FACTOR, CONFIG::MAX_ALLOWED_DEPTH_ID>;

    using Segment256 = detail::NodeStorage256::EntitySegment;
    using Segment65536 = detail::NodeStorage65536::EntitySegment;
    using SegmentGeneral = detail::NodeStorageGeneral::EntitySegment;

    using NodeStorage256 = detail::NodeStorage256;
    using NodeStorage65536 = detail::NodeStorage65536;
    using NodeStorageGeneral = detail::NodeStorageGeneral;

    using NodeGeometry =
      std::conditional_t<CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None, std::monostate, std::vector<typename Base::NodeGeometry>>;

  private: // Data
    std::variant<NodeStorage256, NodeStorage65536, NodeStorageGeneral> m_nodes;
    std::vector<uint8_t> m_nodeDepthIDs;
    std::vector<EntityID> m_entityStorage;
    NodeGeometry m_nodeGeometry;

  private: // Serialization
    static constexpr uint32_t SERIALIZED_VERSION_ID = 0;

    template<typename TArchive, typename TEntityAdapter_, typename TGeometryAdapter_, typename TConfiguration_>
    friend void serialize(TArchive& ar, StaticLinearOrthoTreeCore<TEntityAdapter_, TGeometryAdapter_, TConfiguration_>& core);

  public: // Constructors
    // Default constructor. Requires Create call before usage.
    constexpr StaticLinearOrthoTreeCore() = default;

    constexpr StaticLinearOrthoTreeCore(StaticLinearOrthoTreeCore const&) = default;
    constexpr StaticLinearOrthoTreeCore& operator=(StaticLinearOrthoTreeCore const&) = default;
    constexpr StaticLinearOrthoTreeCore(StaticLinearOrthoTreeCore&&) noexcept = default;
    constexpr StaticLinearOrthoTreeCore& operator=(StaticLinearOrthoTreeCore&&) noexcept = default;

    // Initialize the base octree structure with entity collection
    template<typename TExecMode = SeqExec>
    explicit StaticLinearOrthoTreeCore(
      EA::EntityContainerView entities,
      std::optional<depth_t> maxDepthIDIn = std::nullopt,
      std::optional<TBox> boxSpaceOptional = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {}) noexcept
    {
      [[maybe_unused]] auto isSuccessfullyInsertedAllElements =
        Create(entities, maxDepthIDIn, std::move(boxSpaceOptional), maxElementNoInNode, execMode);
      assert(isSuccessfullyInsertedAllElements);
    }

    // Initialize the base octree structure with entity collection and parallel tree-building option
    template<typename TExecMode>
    StaticLinearOrthoTreeCore(
      TExecMode execMode,
      EntityContainerView entities,
      std::optional<depth_t> maxDepthIDIn = std::nullopt,
      std::optional<TBox> boxSpaceOptional = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES) noexcept
    {
      [[maybe_unused]] auto isSuccessfullyInsertedAllElements =
        Create(entities, maxDepthIDIn, std::move(boxSpaceOptional), maxElementNoInNode, execMode);
      assert(isSuccessfullyInsertedAllElements);
    }

  public:
    constexpr TBox GetBox() const noexcept
    {
      if (GetNodeCount() == 0)
        return GA::MakeBox();

      auto box = GA::MakeBox();
      auto const& minPoint = [&]() -> decltype(auto) {
        if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
          return Base::GetTreeBoxNominalMinPoint();
        else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
          return m_nodeGeometry[GetRootNodeID()];
        else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
        {
          if constexpr (CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
            return Base::GetTreeBoxRealMinPoint();
          else
            return Base::GetTreeBoxNominalMinPoint();
        }
      }();

      auto const& size = [&]() -> decltype(auto) {
        if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
          return Base::GetTreeBoxNominalSize();
        else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
          return Base::GetNodeSize(0);
        else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
        {
          if constexpr (CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
            return Base::GetTreeBoxRealSize();
          else
            return Base::GetTreeBoxNominalSize();
        }
      }();

      detail::static_for<GA::DIMENSION_NO>([&](auto dimensionID) {
        auto const minC = FloatGA::GetPointC(minPoint, dimensionID);
        GA::SetBoxMinC(box, dimensionID, static_cast<TScalar>(minC));
        GA::SetBoxMaxC(box, dimensionID, static_cast<TScalar>(minC + FloatGA::GetPointC(size, dimensionID)));
      });

      return box;
    }


    // Node API
#ifdef ORTHOTREE__PUBLIC_NODE_INTERFACE
  public:
#else
  protected:
#endif
    static NodeID GetRootNodeID() noexcept { return 0; }

    constexpr NodeID GetRootNodeValue() const noexcept { return GetRootNodeID(); }

    constexpr NodeID GetNodeValue(NodeID nodeID) const noexcept { return nodeID; }

    constexpr std::size_t GetNodeCount() const noexcept { return m_nodeDepthIDs.size(); }

    constexpr std::size_t GetNodeEntityCount(NodeValue nodeID) const noexcept
    {
      return std::visit([&](auto const& nodes) { return nodes.nodeEntitySegment[nodeID].length; }, m_nodes);
    }

    constexpr detail::SequenceView<NodeID> GetNodeChildren(NodeValue nodeID) const noexcept
    {
      return std::visit(
        [nodeID](auto const& nodes) {
          if (nodes.nodeChildSegmentBegins.size() <= 1 || nodeID >= nodes.nodeChildSegmentBegins.size() - 1)
            return detail::SequenceView<NodeID>(static_cast<NodeID>(0), static_cast<NodeID>(0));

          return detail::SequenceView<NodeID>(
            static_cast<NodeID>(nodes.nodeChildSegmentBegins[nodeID]), static_cast<NodeID>(nodes.nodeChildSegmentBegins[nodeID + 1]));
        },
        m_nodes);
    }

    constexpr std::span<EntityID const> GetNodeEntities(NodeValue nodeID) const noexcept
    {
      return std::visit(
        [this, nodeID](auto const& nodes) {
          auto const [beginID, length] = nodes.nodeEntitySegment[nodeID];
          return std::span<EntityID const>(&m_entityStorage[beginID], length);
        },
        m_nodes);
    }

    constexpr bool IsNodeEntitiesEmpty(NodeValue nodeID) const noexcept
    {
      return std::visit([nodeID](auto const& nodes) { return nodes.nodeEntitySegment[nodeID].length == 0; }, m_nodes);
    }

    constexpr decltype(auto) GetNodeMinPoint(NodeValue nodeID) const noexcept
    {
      static_assert(CONFIG::NODE_GEOMETRY_STORAGE != NodeGeometryStorage::None, "Real-time min-point calculation is not supported!");

      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
      {
        return m_nodeGeometry[nodeID];
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        return m_nodeGeometry[nodeID].minPoint;
      }
      else
      {
        static_assert(false, "Unsupported node geometry storage!");
      }
    }

    constexpr decltype(auto) GetNodeSize(NodeValue nodeID) const noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint || CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
      {
        return Base::GetNodeSize(m_nodeDepthIDs[nodeID]);
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        return m_nodeGeometry[nodeID].size;
      }
      else
      {
        static_assert(false, "Unsupported node geometry storage!");
      }
    }

    constexpr NodeBox GetNodeBox(NodeValue nodeID) const noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
      {
        return Base::GetNodeBox(m_nodeDepthIDs[nodeID], m_nodeGeometry[nodeID]);
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        auto const& [minPoint, size] = m_nodeGeometry[nodeID];
        return FloatGA::MakeBox(minPoint, FloatGA::Add(minPoint, size));
      }
      else
      {
        static_assert(false, "Unsupported node geometry storage!");
      }
    }

  private: // Build
    constexpr void InitBase(NodeVector const& boxSpaceMinPoint, NodeVector const& boxSpaceSize, depth_t maxDepthID, std::size_t maxElementNo) noexcept
    {
      Base::InitBase(boxSpaceMinPoint, boxSpaceSize, maxDepthID, maxElementNo);

      ORTHOTREE_CRASH_IF(
        GetNodeCount() > 0, "To build/setup/create the tree, use the Create() [recommended] or Init() function. If an already built tree is wanted to be reset, use the Reset() function before Init().");
    }

  private:
    template<typename TExecMode = SeqExec>
    void InitializeMinimalNodeGeometry(EntityContainerView entities, TExecMode execMode = {}) noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        auto const nodeCount = static_cast<uint32_t>(m_nodeDepthIDs.size());
        if (nodeCount == 0)
          return;

        // Group nodes by depth for safe parallel/iterative bottom-up processing
        std::vector<std::vector<uint32_t>> nodesAtDepth(Base::GetMaxDepthID() + 1);
        for (uint32_t i = 0; i < nodeCount; ++i)
          nodesAtDepth[m_nodeDepthIDs[i]].push_back(i);

        auto const processNode = [&](uint32_t nodeID) {
          auto nodeBox = FloatGA::MakeBoxInverted();

          std::visit(
            [&](auto const& nodes) {
              auto const [beginID, length] = nodes.nodeEntitySegment[nodeID];
              for (storage_index_t j = beginID, endID = static_cast<storage_index_t>(beginID) + length; j < endID; ++j)
                detail::UniteInBox<FloatGA, GA>(nodeBox, EA::GetGeometry(entities, m_entityStorage[j]));

              if (nodes.nodeChildSegmentBegins.size() <= static_cast<std::size_t>(nodeID) + 1)
                return;

              auto const childBeginNodeID = nodes.nodeChildSegmentBegins[nodeID];
              auto const childEndNodeID = nodes.nodeChildSegmentBegins[nodeID + 1];
              for (auto childID = childBeginNodeID; childID < childEndNodeID; ++childID)
                FloatGA::UniteBoxes(nodeBox, GetNodeBox(childID));
            },
            m_nodes);

          m_nodeGeometry[nodeID] = { FloatGA::GetBoxMinPoint(nodeBox), FloatGA::GetBoxSize(nodeBox) };
        };

        // Process depths bottom-up
        for (int d = static_cast<int>(Base::GetMaxDepthID()); d >= 0; --d)
        {
          auto const& currentLevelNodes = nodesAtDepth[d];
          if (currentLevelNodes.empty())
            continue;

          ORTHOTREE_EXEC_POL_DEF(ep);
          std::for_each(ORTHOTREE_EXEC_POL_ADD(ep) currentLevelNodes.begin(), currentLevelNodes.end(), processNode);
        }
      }
    }

  private:
    constexpr std::size_t GetMaxPossibleNodeCount(std::size_t entityCount) const noexcept
    {
      if (entityCount == 0)
        return 0;

      // Assuming perfect tree
      // - All entities are in a leaf node as a single entity

      auto const calculateNodeNum = [](depth_t depthID) noexcept -> std::size_t {
        auto const totalBits = static_cast<std::size_t>(GA::DIMENSION_NO) * (static_cast<std::size_t>(depthID) + 1);
        if (totalBits >= sizeof(std::size_t) * CHAR_BIT)
          return std::numeric_limits<std::size_t>::max();

        return (detail::pow2(totalBits) - 1) / (SI::CHILD_NO - 1);
      };

      auto const maxNodeNumByMaxDepth = calculateNodeNum(Base::GetMaxDepthID());
      auto const possiblyFullLevels = std::min(Base::GetMaxDepthID(), static_cast<depth_t>(std::bit_width(entityCount - 1) / GA::DIMENSION_NO));
      auto const fullNodes = calculateNodeNum(possiblyFullLevels);
      auto const tailLevels = Base::GetMaxDepthID() - possiblyFullLevels;

      std::size_t maxNodeNumByEntities = std::numeric_limits<std::size_t>::max();
      if (fullNodes != std::numeric_limits<std::size_t>::max())
      {
        if (tailLevels == 0 || entityCount <= (std::numeric_limits<std::size_t>::max() - fullNodes) / tailLevels)
          maxNodeNumByEntities = fullNodes + tailLevels * entityCount;
      }

      return std::min(maxNodeNumByEntities, maxNodeNumByMaxDepth);
    }

    constexpr void InitNodeGeometry(NodeID nodeID, SI::Location location, MGSI const& spaceIndexing) noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
      {
        return;
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
      {
        auto const mortonNodeID = spaceIndexing.GetNodeID(location);
        auto const nodeCenter = spaceIndexing.CalculateNodeCenter(mortonNodeID);
        auto const& nodeHalfSize = Base::GetNodeSize(location.GetDepthID() + 1);

        m_nodeGeometry[nodeID] = FloatGA::Subtract(nodeCenter, nodeHalfSize);
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        return;
      }
      else
      {
        static_assert(false, "Unsupported node geometry storage!");
      }
    }

    template<typename TNodeStorage>
    static constexpr bool IsFit(std::size_t entityCount, std::size_t maxNodeCount) noexcept
    {
      return maxNodeCount < std::numeric_limits<typename TNodeStorage::NodeSegmentIndex>::max() &&
             entityCount < std::numeric_limits<typename TNodeStorage::EntitySegment::Begin>::max() &&
             entityCount < std::numeric_limits<typename TNodeStorage::EntitySegment::Length>::max();
    }

#if defined(__GNUC__) && !defined(__clang__) && __GNUC__ >= 11
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wstringop-overflow"
#pragma GCC diagnostic ignored "-Warray-bounds"
#endif
    constexpr NodeID CreateNode(SI::Location location, storage_index_t nodeEntityBeginID, storage_index_t nodeEntityCount, uint32_t childNodeCount, MGSI const& spaceIndexing) noexcept
    {
      auto const nodeID = static_cast<NodeID>(m_nodeDepthIDs.size());

      m_nodeDepthIDs.push_back(static_cast<uint8_t>(location.GetDepthID()));
      std::visit(
        [&](auto& nodes) {
          using NodeStorage = std::decay_t<decltype(nodes)>;
          using EntitySegment = typename NodeStorage::EntitySegment;
          using NodeSegmentIndex = typename NodeStorage::NodeSegmentIndex;

          nodes.nodeEntitySegment.push_back(
            EntitySegment{ static_cast<typename EntitySegment::Begin>(nodeEntityBeginID), static_cast<typename EntitySegment::Length>(nodeEntityCount) });

          // Child node segment is filled if there are child nodes. Leaf nodes' segments are not created to save space, and GetNodeChildren() returns empty view for them.
          if (childNodeCount > 0)
          {
            nodes.nodeChildSegmentBegins.resize(nodeID + 2, nodes.nodeChildSegmentBegins.back());
            nodes.nodeChildSegmentBegins.back() += static_cast<NodeSegmentIndex>(childNodeCount);
          }
        },
        m_nodes);

      if constexpr (!std::is_same_v<decltype(m_nodeGeometry), std::monostate>)
      {
        m_nodeGeometry.push_back({});
      }
      InitNodeGeometry(nodeID, location, spaceIndexing);
      return nodeID;
    }
#if defined(__GNUC__) && !defined(__clang__) && __GNUC__ >= 11
#pragma GCC diagnostic pop
#endif

    // Build the tree in depth-first order
    template<bool ARE_LOCATIONS_SORTED>
    constexpr void Build(auto const& rootBeginLocationIt, auto const& rootEndLocationIt, MGSI const& spaceIndexing) noexcept
    {
      // Breadth-first build is required to ensure continuous addition of child nodes in nodeChildIDs

      struct NodeProcessingData
      {
        typename SI::Location location = {};
        storage_index_t beginID = 0, length = 0;
      };

      using LCAC = typename SI::template LowestCommonAncestorCalculator<EA::GEOMETRY_TYPE != OrthoTree::GeometryType::Point>;

      auto nodeQueue = std::queue<NodeProcessingData>();
      nodeQueue.push(NodeProcessingData{ {}, 0, detail::size<storage_index_t>(rootBeginLocationIt, rootEndLocationIt) });

      while (!nodeQueue.empty())
      {
        auto [location, nodeEntityBeginID, nodeEntityCount] = nodeQueue.front();
        nodeQueue.pop();

        auto depthID = location.GetDepthID();

        if (nodeEntityCount <= Base::GetMaxElementNum() || depthID >= Base::GetMaxDepthID())
        {
          CreateNode(location, nodeEntityBeginID, nodeEntityCount, 0, spaceIndexing);
          continue;
        }

        auto beginIt = rootBeginLocationIt + nodeEntityBeginID;
        auto endIt = beginIt + nodeEntityCount;
        auto const endID = nodeEntityBeginID + nodeEntityCount;

        storage_index_t nonRefinableEntityCount = 0;
        if constexpr (EA::GEOMETRY_TYPE == OrthoTree::GeometryType::Box)
        {
          auto nonRefinableEndIt = beginIt;
          if constexpr (ARE_LOCATIONS_SORTED)
          {
            nonRefinableEndIt =
              std::partition_point(beginIt, endIt, [depthID](auto const& location) { return location.GetFirst().GetDepthID() == depthID; });
          }
          else
          {
            nonRefinableEndIt = std::partition(beginIt, endIt, [depthID](auto const& location) { return location.GetFirst().GetDepthID() == depthID; });
          }

          if (beginIt != nonRefinableEndIt)
          {
            nonRefinableEntityCount = detail::size<storage_index_t>(beginIt, nonRefinableEndIt);
            if (nonRefinableEntityCount == nodeEntityCount)
            {
              CreateNode(location, nodeEntityBeginID, nodeEntityCount, 0, spaceIndexing);
              continue;
            }

            beginIt = nonRefinableEndIt;
          }
        }
        auto beginID = nodeEntityBeginID + nonRefinableEntityCount;

        ++depthID;
        auto const examinedLevelID = Base::GetExaminationLevelID(depthID);

        uint32_t childNodeCount = 0;
        while (beginID < endID)
        {
          auto const& pivot = (*beginIt).GetFirst();
          auto const childChecker = typename SI::ChildCheckerFixedDepth(examinedLevelID, pivot.GetLocationID());

          auto lcah = LCAC(pivot);
          auto childEndIt = [&] {
            if constexpr (ARE_LOCATIONS_SORTED)
            {
              auto childEndIt =
                std::partition_point(beginIt, endIt, [&](auto const& location) { return childChecker.Test(location.GetFirst().GetLocationID()); });
              for (auto it = beginIt; it != childEndIt; ++it)
                lcah.Add((*it).GetFirst());

              return childEndIt;
            }
            else
            {
              return Partitioning::partition(
                beginIt,
                endIt,
                [&](auto const& location) { return childChecker.Test(location.GetFirst().GetLocationID()); },
                [&](auto const& loc) { lcah.Add(loc.GetFirst()); });
            }
          }();

          auto childEntityCount = detail::size<storage_index_t>(beginIt, childEndIt);
          nodeQueue.push(NodeProcessingData{ lcah.GetLocation(Base::GetMaxDepthID()), beginID, childEntityCount });

          ++childNodeCount;
          beginID += childEntityCount;
          beginIt = childEndIt;
        }

        CreateNode(location, nodeEntityBeginID, nonRefinableEntityCount, childNodeCount, spaceIndexing);
      }
    }

  public: // Create
    // Create
    template<typename TExecMode = SeqExec, bool ARE_ENTITIES_SURELY_IN_MODELSPACE = false>
    bool Create(
      EntityContainerView entities,
      std::optional<depth_t> maxDepthIn = std::nullopt,
      std::optional<TBox> boxSpaceOptional = std::nullopt,
      std::size_t maxElementNumInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {}) noexcept
    {
      auto const entityCount = entities.size();
      auto const boxSpace =
        boxSpaceOptional ? detail::ConvertBox<FloatGA, GA>(*boxSpaceOptional) : (entityCount > 0 ? Base::ComputeBoundingBox(entities) : FloatGA::MakeBox());
      constexpr depth_t MAX_DEPTH_LIMIT = std::min(CONFIG::MAX_ALLOWED_DEPTH_ID, SI::MAX_THEORETICAL_DEPTH_ID);
      auto const maxDepthID =
        (!maxDepthIn || maxDepthIn == depth_t{}) ? detail::EstimateMaxDepth<GA::DIMENSION_NO, MAX_DEPTH_LIMIT>(entityCount, maxElementNumInNode) : *maxDepthIn;
      auto const spaceIndexing = MGSI(maxDepthID, boxSpace);
      InitBase(spaceIndexing.GetMinPoint(), spaceIndexing.GetSize(), maxDepthID, maxElementNumInNode);

      if (entityCount == 0)
        return true;


      auto mortonIDs = std::vector<typename SI::Location>(entityCount);
      m_entityStorage.resize(entityCount);

      auto locationsZip = detail::zip_view(mortonIDs, m_entityStorage);
      using Location = decltype(locationsZip)::iterator::value_type;

      ORTHOTREE_EXEC_POL_DEF(epf); // GCC 11.3
      std::transform(ORTHOTREE_EXEC_POL_ADD(epf) entities.begin(), entities.end(), locationsZip.begin(), [&](auto const& entity) -> Location {
        return { spaceIndexing.GetLocation(EA::GetGeometry(entity)), EA::GetEntityID(entities, entity) };
      });

      bool outOfSpace = false;
      auto endIt = locationsZip.end();
      if constexpr (!ARE_ENTITIES_SURELY_IN_MODELSPACE && !CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
      {
        endIt = std::partition(locationsZip.begin(), endIt, [](auto const& element) { return element.GetFirst().GetDepthID() != INVALID_DEPTH; });
        outOfSpace = endIt != locationsZip.end();
        if (outOfSpace)
          m_entityStorage.resize(detail::size(locationsZip.begin(), endIt));
      }

      constexpr bool ARE_LOCATIONS_SORTED = std::is_same_v<TExecMode, ExecutionTags::Parallel>;
      if constexpr (ARE_LOCATIONS_SORTED)
      {
        ORTHOTREE_EXEC_POL_DEF(eps); // GCC 11.3
        std::sort(ORTHOTREE_EXEC_POL_ADD(eps) locationsZip.begin(), endIt, [](auto const& l, auto const& r) {
          using std::get;
          return get<0>(l) < get<0>(r);
        });
      }

      auto const maxNodeCount = GetMaxPossibleNodeCount(entityCount);
      if (IsFit<NodeStorage256>(entityCount, maxNodeCount))
        m_nodes = NodeStorage256{ .nodeChildSegmentBegins = { 1 }, .nodeEntitySegment = {} };
      else if (IsFit<NodeStorage65536>(entityCount, maxNodeCount))
        m_nodes = NodeStorage65536{ .nodeChildSegmentBegins = { 1 }, .nodeEntitySegment = {} };
      else
        m_nodes = NodeStorageGeneral{ .nodeChildSegmentBegins = { 1 }, .nodeEntitySegment = {} };

      auto const estimatedNodeNum =
        detail::EstimateNodeNumber<GA::DIMENSION_NO, MAX_DEPTH_LIMIT>(entityCount, maxDepthID, maxElementNumInNode);

      std::visit(
        [&](auto& nodes) {
          nodes.nodeChildSegmentBegins.reserve(estimatedNodeNum);
          nodes.nodeEntitySegment.reserve(estimatedNodeNum);
        },
        m_nodes);

      m_nodeDepthIDs.reserve(estimatedNodeNum);
      if constexpr (!std::is_same_v<decltype(m_nodeGeometry), std::monostate>)
        m_nodeGeometry.reserve(estimatedNodeNum);

      Build<ARE_LOCATIONS_SORTED>(locationsZip.begin(), endIt, spaceIndexing);
      InitializeMinimalNodeGeometry(entities, execMode);
      return !outOfSpace;
    }

  public: // Create
    // Create
    template<typename TExecMode = SeqExec>
    static bool Create(
      StaticLinearOrthoTreeCore& tree,
      EntityContainerView entities,
      std::optional<depth_t> maxDepthIn = std::nullopt,
      std::optional<TBox> boxSpaceOptional = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {}) noexcept
    {
      return tree.Create<TExecMode>(entities, maxDepthIn, std::move(boxSpaceOptional), maxElementNoInNode, execMode);
    }

#ifdef ORTHOTREE__PUBLIC_LINEARDATA_INTERFACE
  public:
#else
  protected:
#endif
    auto const& GetNodes() const noexcept { return m_nodes; }
    auto const& GetNodeGeometries() const noexcept { return m_nodeGeometry; }
    auto const& GetNodeDepthIDs() const noexcept { return m_nodeDepthIDs; }
    auto const& GetEntityStorage() const noexcept { return m_entityStorage; }
  };
} // namespace OrthoTree
