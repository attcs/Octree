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

//////////////////////////////////////////////////////////////////////////
// Container type to make easier the OrthoTree usage
//////////////////////////////////////////////////////////////////////////


#include "../adapters/general.h"

#include "../core/entity_adapter.h"
#include "../core/types.h"

#include "../detail/common.h"
#include "../detail/utils.h"

#include <algorithm>
#include <concepts>
#include <ranges>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>


namespace OrthoTree
{
  template<typename TOrthoTreeCore>
  class OrthoTreeManaged
  {
  public:
    using CONFIG = typename TOrthoTreeCore::CONFIG;

    using GA = typename TOrthoTreeCore::GA;

    using TScalar = typename GA::Scalar;
    using TFloatScalar = typename GA::FloatScalar;
    using TVector = typename GA::Vector;
    using TBox = typename GA::Box;
    using TRay = typename GA::Ray;
    using TPlane = typename GA::Plane;

    using EA = typename TOrthoTreeCore::EA;
    using Entity = typename EA::Entity;
    using EntityID = typename EA::EntityID;
    using EntityContainer = EA::EntityContainer;
    using EntityContainerView = typename EA::EntityContainerView;

    using QueryCondition = typename TOrthoTreeCore::QueryCondition;

  protected:
    TOrthoTreeCore m_tree;
    EntityContainer m_entities;

  private:
    static constexpr uint32_t SERIALIZED_VERSION_ID = 0;

    template<typename TArchive, typename TOrthoTreeCore_>
    friend void serialize(TArchive& ar, OrthoTreeManaged<TOrthoTreeCore_>& core);

  protected:
    template<typename TExecMode>
    constexpr void FinalizeCreateWithBoxSpace(
      bool isAllCreated,
      std::optional<depth_t> maxDepthID,
      std::optional<TBox> boxSpace,
      std::size_t maxElementNoInNode,
      TExecMode execMode) noexcept
    {
      if (isAllCreated)
        return;

      auto keptIDs = m_tree.GetEntitiesBreadthFirst();
      if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
      {
        auto keptSet = std::unordered_set<EntityID, typename EA::Hash>(keptIDs.begin(), keptIDs.end());
        std::vector<EntityID> toRemove;
        for (auto const& item : m_entities)
        {
          auto const id = EA::GetEntityID(m_entities, item);
          if (!keptSet.contains(id))
            toRemove.push_back(id);
        }
        for (auto const& id : toRemove)
          EA::Erase(m_entities, id);
      }
      else if constexpr (
        EA::ENTITY_ID_STRATEGY == EntityIdStrategy::ContiguousIndex &&
        requires(EntityContainer& c) {
          c.resize(std::size_t{});
          c[std::size_t{}];
        })
      {
        std::sort(keptIDs.begin(), keptIDs.end());
        std::size_t writeIdx = 0;
        for (auto const id : keptIDs)
        {
          auto const readIdx = static_cast<std::size_t>(id);
          if (writeIdx != readIdx)
            m_entities[writeIdx] = std::move(m_entities[readIdx]);
          ++writeIdx;
        }
        m_entities.resize(writeIdx);

        if constexpr (requires { m_tree.Reset(); })
          m_tree.Reset();
        else
          m_tree = TOrthoTreeCore{};

        TOrthoTreeCore::Create(m_tree, m_entities, maxDepthID, std::move(boxSpace), maxElementNoInNode, execMode);
      }
    }

  private:
    template<typename TCandidate>
    constexpr EntityID GetEntityIDForCandidate(TCandidate const& candidate) const noexcept
    {
      if constexpr (std::same_as<std::remove_cvref_t<TCandidate>, Entity>)
        return EA::GetEntityID(m_entities, candidate);
      else if constexpr (detail::HasFirst<Entity> && detail::HasFirst<TCandidate>)
        return static_cast<EntityID>(candidate.first);
      else
        return EA::GetEntityID(m_entities, candidate);
    }

  public: // Constructors
    constexpr explicit OrthoTreeManaged() noexcept = default;

  public: // Constructors without box space
    // Constructor for any contiguous container with runtime parallel parameter
    template<typename TExecMode = SeqExec>
    explicit OrthoTreeManaged(
      std::span<Entity const> const& geometryCollection,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {}) noexcept
      requires(EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed && detail::HasCreateSimple<TOrthoTreeCore>)
    : m_entities(geometryCollection.begin(), geometryCollection.end())
    {
#ifndef __cpp_lib_execution
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      TOrthoTreeCore::Create(m_tree, m_entities, maxElementNoInNode, execMode);
    }

    // Constructor for any copyable container with runtime parallel parameter
    template<typename TExecMode = SeqExec>
    explicit OrthoTreeManaged(
      EntityContainer const& geometryCollection, std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES, TExecMode execMode = {}) noexcept
      requires(detail::HasCreateSimple<TOrthoTreeCore>)
    : m_entities(geometryCollection)
    {
#ifndef __cpp_lib_execution
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      TOrthoTreeCore::Create(m_tree, m_entities, maxElementNoInNode, execMode);
    }

    // Constructor for any movable container with runtime parallel parameter
    template<typename TExecMode = SeqExec>
    explicit OrthoTreeManaged(
      EntityContainer&& geometryCollection, std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES, TExecMode execMode = {}) noexcept
      requires(detail::HasCreateSimple<TOrthoTreeCore>)
    : m_entities(std::move(geometryCollection))
    {
#ifndef __cpp_lib_execution
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      TOrthoTreeCore::Create(m_tree, m_entities, maxElementNoInNode, execMode);
    }

    // Constructor for any contiguous container with compile-time parallel parameter
    template<typename TExecMode>
    explicit OrthoTreeManaged(
      TExecMode execMode,
      std::span<Entity const> const& geometryCollection,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES) noexcept
      requires(EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed && detail::HasCreateSimple<TOrthoTreeCore>)
    : m_entities(geometryCollection.begin(), geometryCollection.end())
    {
#ifdef __cpp_lib_execution
#else
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      TOrthoTreeCore::Create(m_tree, m_entities, maxElementNoInNode, execMode);
    }

    // Constructor for any copyable container compile-time parallel parameter
    template<typename TExecMode>
    explicit OrthoTreeManaged(
      TExecMode execMode, EntityContainer const& geometryCollection, std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES) noexcept
      requires(detail::HasCreateSimple<TOrthoTreeCore>)
    : m_entities(geometryCollection)
    {
#ifdef __cpp_lib_execution
#else
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      TOrthoTreeCore::Create(m_tree, m_entities, maxElementNoInNode, execMode);
    }

    // Constructor for any movable container with compile-time parallel parameter
    template<typename TExecMode>
    explicit OrthoTreeManaged(
      TExecMode execMode, EntityContainer&& geometryCollection, std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES) noexcept
      requires(detail::HasCreateSimple<TOrthoTreeCore>)
    : m_entities(std::move(geometryCollection))
    {
#ifdef __cpp_lib_execution
#else
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      TOrthoTreeCore::Create(m_tree, m_entities, maxElementNoInNode, execMode);
    }

    template<typename TExecMode = SeqExec>
    static OrthoTreeManaged Create(
      std::span<Entity const> const& entities, std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES, TExecMode execMode = {}) noexcept
      requires(EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed && detail::HasCreateSimple<TOrthoTreeCore>)
    {
      auto otc = OrthoTreeManaged();
      otc.m_entities = EntityContainer(entities.begin(), entities.end());
      TOrthoTreeCore::Create(otc.m_tree, otc.m_entities, maxElementNoInNode, execMode);
      return otc;
    }

    template<typename TExecMode = SeqExec>
    static OrthoTreeManaged Create(
      EntityContainer const& entities, std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES, TExecMode execMode = {}) noexcept
      requires(detail::HasCreateSimple<TOrthoTreeCore>)
    {
      auto otc = OrthoTreeManaged();
      otc.m_entities = entities;
      TOrthoTreeCore::Create(otc.m_tree, otc.m_entities, maxElementNoInNode, execMode);
      return otc;
    }

    template<typename TExecMode = SeqExec>
    static OrthoTreeManaged Create(
      EntityContainer&& entities, std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES, TExecMode execMode = {}) noexcept
      requires(detail::HasCreateSimple<TOrthoTreeCore>)
    {
      auto otc = OrthoTreeManaged();
      otc.m_entities = std::move(entities);
      TOrthoTreeCore::Create(otc.m_tree, otc.m_entities, maxElementNoInNode, execMode);
      return otc;
    }


  public: // Constructors with box space
    explicit OrthoTreeManaged(
      TBox const& boxSpace,
      std::optional<depth_t> maxDepthID = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES) noexcept
      requires(detail::HasCreateWithBoxSpaceV<TOrthoTreeCore>)
    {
      constexpr depth_t defaultMaxDepth = []() consteval {
        if constexpr (requires { TOrthoTreeCore::SI::MAX_THEORETICAL_DEPTH_ID; })
          return std::min(CONFIG::MAX_ALLOWED_DEPTH_ID, TOrthoTreeCore::SI::MAX_THEORETICAL_DEPTH_ID);
        else
          return CONFIG::MAX_ALLOWED_DEPTH_ID;
      }();
      m_tree.Init(boxSpace, maxDepthID.value_or(defaultMaxDepth), maxElementNoInNode);
    }

    // Constructor for any contiguous container with runtime parallel parameter
    template<typename TExecMode = SeqExec>
    explicit OrthoTreeManaged(
      std::span<Entity const> const& geometryCollection,
      std::optional<depth_t> maxDepthID = std::nullopt,
      std::optional<TBox> boxSpace = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {}) noexcept
      requires(EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed && detail::HasCreateWithBoxSpaceV<TOrthoTreeCore>)
    : m_entities(geometryCollection.begin(), geometryCollection.end())
    {
#ifndef __cpp_lib_execution
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      bool const isAllCreated = TOrthoTreeCore::Create(m_tree, m_entities, maxDepthID, boxSpace, maxElementNoInNode, execMode);
      FinalizeCreateWithBoxSpace(isAllCreated, maxDepthID, std::move(boxSpace), maxElementNoInNode, execMode);
    }

    // Constructor for any copyable container with runtime parallel parameter
    template<typename TExecMode = SeqExec>
    explicit OrthoTreeManaged(
      EntityContainer const& geometryCollection,
      std::optional<depth_t> maxDepthID = std::nullopt,
      std::optional<TBox> boxSpace = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {}) noexcept
      requires(detail::HasCreateWithBoxSpaceV<TOrthoTreeCore>)
    : m_entities(geometryCollection)
    {
#ifndef __cpp_lib_execution
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      bool const isAllCreated = TOrthoTreeCore::Create(m_tree, m_entities, maxDepthID, boxSpace, maxElementNoInNode, execMode);
      FinalizeCreateWithBoxSpace(isAllCreated, maxDepthID, std::move(boxSpace), maxElementNoInNode, execMode);
    }

    // Constructor for any movable container with runtime parallel parameter
    template<typename TExecMode = SeqExec>
    explicit OrthoTreeManaged(
      EntityContainer&& geometryCollection,
      std::optional<depth_t> maxDepthID = std::nullopt,
      std::optional<TBox> boxSpace = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {}) noexcept
      requires(detail::HasCreateWithBoxSpaceV<TOrthoTreeCore>)
    : m_entities(std::move(geometryCollection))
    {
#ifndef __cpp_lib_execution
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      bool const isAllCreated = TOrthoTreeCore::Create(m_tree, m_entities, maxDepthID, boxSpace, maxElementNoInNode, execMode);
      FinalizeCreateWithBoxSpace(isAllCreated, maxDepthID, std::move(boxSpace), maxElementNoInNode, execMode);
    }

    // Constructor for any contiguous container with compile-time parallel parameter
    template<typename TExecMode>
    explicit OrthoTreeManaged(
      TExecMode execMode,
      std::span<Entity const> const& geometryCollection,
      std::optional<depth_t> maxDepthID = std::nullopt,
      std::optional<TBox> boxSpace = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES) noexcept
      requires(EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed && detail::HasCreateWithBoxSpaceV<TOrthoTreeCore>)
    : m_entities(geometryCollection.begin(), geometryCollection.end())
    {
#ifdef __cpp_lib_execution
#else
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      bool const isAllCreated = TOrthoTreeCore::Create(m_tree, m_entities, maxDepthID, boxSpace, maxElementNoInNode, execMode);
      FinalizeCreateWithBoxSpace(isAllCreated, maxDepthID, std::move(boxSpace), maxElementNoInNode, execMode);
    }

    // Constructor for any copyable container compile-time parallel parameter
    template<typename TExecMode>
    explicit OrthoTreeManaged(
      TExecMode execMode,
      EntityContainer const& geometryCollection,
      std::optional<depth_t> maxDepthID = std::nullopt,
      std::optional<TBox> boxSpace = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES) noexcept
      requires(detail::HasCreateWithBoxSpaceV<TOrthoTreeCore>)
    : m_entities(geometryCollection)
    {
#ifdef __cpp_lib_execution
#else
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      bool const isAllCreated = TOrthoTreeCore::Create(m_tree, m_entities, maxDepthID, boxSpace, maxElementNoInNode, execMode);
      FinalizeCreateWithBoxSpace(isAllCreated, maxDepthID, std::move(boxSpace), maxElementNoInNode, execMode);
    }

    // Constructor for any movable container with compile-time parallel parameter
    template<typename TExecMode>
    explicit OrthoTreeManaged(
      TExecMode execMode,
      EntityContainer&& geometryCollection,
      std::optional<depth_t> maxDepthID = std::nullopt,
      std::optional<TBox> boxSpace = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES) noexcept
      requires(detail::HasCreateWithBoxSpaceV<TOrthoTreeCore>)
    : m_entities(std::move(geometryCollection))
    {
#ifdef __cpp_lib_execution
#else
      static_assert(!std::is_same_v<TExecMode, ExecutionTags::Parallel>, "Parallel creation is based on execution policies. __cpp_lib_execution is required.");
#endif
      bool const isAllCreated = TOrthoTreeCore::Create(m_tree, m_entities, maxDepthID, boxSpace, maxElementNoInNode, execMode);
      FinalizeCreateWithBoxSpace(isAllCreated, maxDepthID, std::move(boxSpace), maxElementNoInNode, execMode);
    }

    template<typename TExecMode = SeqExec>
    static OrthoTreeManaged Create(
      std::span<Entity const> const& entities,
      std::optional<depth_t> maxDepthID = std::nullopt,
      std::optional<TBox> boxSpace = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {}) noexcept
      requires(EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed && detail::HasCreateWithBoxSpaceV<TOrthoTreeCore>)
    {
      auto otc = OrthoTreeManaged();
      otc.m_entities = EntityContainer(entities.begin(), entities.end());
      bool const isAllCreated = TOrthoTreeCore::Create(otc.m_tree, otc.m_entities, maxDepthID, boxSpace, maxElementNoInNode, execMode);
      otc.FinalizeCreateWithBoxSpace(isAllCreated, maxDepthID, std::move(boxSpace), maxElementNoInNode, execMode);
      return otc;
    }

    template<typename TExecMode = SeqExec>
    static OrthoTreeManaged Create(
      EntityContainer const& entities,
      std::optional<depth_t> maxDepthID = std::nullopt,
      std::optional<TBox> boxSpace = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {}) noexcept
      requires(detail::HasCreateWithBoxSpaceV<TOrthoTreeCore>)
    {
      auto otc = OrthoTreeManaged();
      otc.m_entities = entities;
      bool const isAllCreated = TOrthoTreeCore::Create(otc.m_tree, otc.m_entities, maxDepthID, boxSpace, maxElementNoInNode, execMode);
      otc.FinalizeCreateWithBoxSpace(isAllCreated, maxDepthID, std::move(boxSpace), maxElementNoInNode, execMode);
      return otc;
    }

    template<typename TExecMode = SeqExec>
    static OrthoTreeManaged Create(
      EntityContainer&& entities,
      std::optional<depth_t> maxDepthID = std::nullopt,
      std::optional<TBox> boxSpace = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {}) noexcept
      requires(detail::HasCreateWithBoxSpaceV<TOrthoTreeCore>)
    {
      auto otc = OrthoTreeManaged();
      otc.m_entities = std::move(entities);
      bool const isAllCreated = TOrthoTreeCore::Create(otc.m_tree, otc.m_entities, maxDepthID, boxSpace, maxElementNoInNode, execMode);
      otc.FinalizeCreateWithBoxSpace(isAllCreated, maxDepthID, std::move(boxSpace), maxElementNoInNode, execMode);
      return otc;
    }

  public: // Member functions
    constexpr TOrthoTreeCore const& GetCore() const noexcept { return m_tree; }
    constexpr EntityContainer const& GetData() const noexcept { return m_entities; }

    constexpr TBox GetBox() const noexcept { return m_tree.GetBox(); }

    constexpr void Init(TBox const& boxSpace, depth_t maxDepthID, std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES) noexcept
    {
      m_tree.Init(boxSpace, maxDepthID, maxElementNoInNode);
    }

    // Get entity by ID
    constexpr decltype(auto) Get(EntityID entityID) const noexcept { return EA::GetEntity(m_entities, entityID); }

    // Add entity with tree rebalancing
    template<typename TEntity = Entity>
    constexpr std::optional<EntityID> Add(TEntity&& newEntity, InsertionMode insertionMode = InsertionMode::Balanced) noexcept
      requires(std::is_convertible_v<TEntity, Entity>)
    {
      if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
      {
        auto const entityID = GetEntityIDForCandidate(newEntity);
        if (EA::Contains(m_entities, entityID))
          return std::nullopt;
      }

      auto const newEntityID = EA::Insert(m_entities, std::forward<TEntity>(newEntity));
      bool isInserted = false;
      switch (insertionMode)
      {
      case InsertionMode::Balanced: isInserted = m_tree.Insert(newEntityID, EA::GetGeometry(m_entities, newEntityID), m_entities); break;
      case InsertionMode::LowestLeaf:
      case InsertionMode::ExistingLeaf:
        isInserted = m_tree.InsertIntoLeaf(newEntityID, EA::GetGeometry(m_entities, newEntityID), insertionMode);
        break;
      }

      if (!isInserted)
      {
        EA::Erase(m_entities, newEntityID);
        return std::nullopt;
      }

      return newEntityID;
    }

    // Add entity with tree rebalancing if it is not yet added
    template<typename TEntity = Entity>
    constexpr std::optional<EntityID> AddUnique(
      TEntity&& newEntity, TFloatScalar tolerance = GA::BASE_TOLERANCE, InsertionMode insertionMode = InsertionMode::Balanced) noexcept
      requires(std::is_convertible_v<TEntity, Entity>)
    {
      if constexpr (std::same_as<std::remove_cvref_t<TEntity>, Entity>)
      {
        if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
        {
          auto const entityID = EA::GetEntityID(m_entities, newEntity);
          if (EA::Contains(m_entities, entityID))
            return std::nullopt;
        }

        if (m_tree.Contains(EA::GetGeometry(newEntity), m_entities, tolerance))
          return std::nullopt;

        return Add(std::forward<TEntity>(newEntity), insertionMode);
      }
      else
      {
        if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
        {
          auto const entityID = GetEntityIDForCandidate(newEntity);
          if (EA::Contains(m_entities, entityID))
            return std::nullopt;
        }

        Entity convertedEntity(std::forward<TEntity>(newEntity));
        if (m_tree.Contains(EA::GetGeometry(convertedEntity), m_entities, tolerance))
          return std::nullopt;

        return Add(std::move(convertedEntity), insertionMode);
      }
    }

    // Add multiple entities (Bulk Insertion)
    // Accepted entity ranges:
    // - TContainer<Entity>
    // Note:
    // - If the container is not keyed, if any entity is failed to insert, nothing will be inserted.
    // - The tree will not be rebalanced after insertion.
    template<typename TEntityRange, typename TExecMode = SeqExec>
    constexpr bool Add(TEntityRange&& newEntities, TExecMode execMode = {}) noexcept
      requires(requires { newEntities.size(); } && !std::is_same_v<std::remove_cvref_t<TEntityRange>, Entity>)
    {
      if (newEntities.empty())
        return true;

      if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
      {
        using EntityGeometry = typename EA::Geometry;
        auto seenIDs = std::unordered_set<EntityID, typename EA::Hash>{};
        auto uniqueTreeInputs = std::vector<std::pair<EntityID, EntityGeometry>>{};
        uniqueTreeInputs.reserve(newEntities.size());

        bool hasDuplicateKey = false;
        for (auto const& entity : newEntities)
        {
          auto const id = GetEntityIDForCandidate(entity);
          if (EA::Contains(m_entities, id) || !seenIDs.insert(id).second)
          {
            hasDuplicateKey = true;
            continue;
          }
          uniqueTreeInputs.emplace_back(id, EA::GetGeometry(entity));
        }

        if (uniqueTreeInputs.empty())
          return !hasDuplicateKey;

        auto failedEntities = std::unordered_set<EntityID, typename EA::Hash>{};
        auto const isAllEntitiesInserted = m_tree.Insert(uniqueTreeInputs, m_entities, execMode, &failedEntities);

        if constexpr (requires { m_entities.reserve(0); })
          m_entities.reserve(m_entities.size() + uniqueTreeInputs.size() - failedEntities.size());

        for (auto&& entity : newEntities)
        {
          auto const id = GetEntityIDForCandidate(entity);
          if (EA::Contains(m_entities, id) || failedEntities.contains(id))
            continue;

          if constexpr (!std::is_lvalue_reference_v<TEntityRange> && !std::ranges::view<std::remove_cvref_t<TEntityRange>>)
            EA::Insert(m_entities, std::move(entity));
          else
            EA::Insert(m_entities, entity);
        }

        return isAllEntitiesInserted && !hasDuplicateKey;
      }
      else
      {
        auto failedEntities = std::unordered_set<EntityID, typename EA::Hash>{};
        auto const isAllEntitiesInserted = m_tree.Insert(newEntities, m_entities, execMode, &failedEntities);
        if (!isAllEntitiesInserted)
          return false;

        if constexpr (requires { m_entities.reserve(0); })
          m_entities.reserve(m_entities.size() + newEntities.size());

        for (auto&& entity : newEntities)
        {
          if constexpr (!std::is_lvalue_reference_v<TEntityRange> && !std::ranges::view<std::remove_cvref_t<TEntityRange>>)
            EA::Insert(m_entities, std::move(entity));
          else
            EA::Insert(m_entities, entity);
        }

        return true;
      }
    }

    // Replace entity to the changedEntity
    template<typename TEntity = Entity>
    constexpr bool Update(EntityID entityID, TEntity&& changedEntity, InsertionMode insertionMode = InsertionMode::Balanced) noexcept
      requires(EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed && std::is_convertible_v<TEntity, Entity>)
    {
      if (!EA::Contains(m_entities, entityID))
        return false;

      auto oldEntity = EA::Exchange(m_entities, entityID, std::forward<decltype(changedEntity)>(changedEntity));
      bool isInserted = false;
      switch (insertionMode)
      {
      case InsertionMode::Balanced:
        isInserted = m_tree.Update(entityID, EA::GetGeometry(oldEntity), EA::GetGeometry(m_entities, entityID), m_entities);
        break;

      case InsertionMode::ExistingLeaf:
      case InsertionMode::LowestLeaf:
        isInserted = m_tree.Update(entityID, EA::GetGeometry(oldEntity), EA::GetGeometry(m_entities, entityID), insertionMode);
        break;
      }

      if (!isInserted)
        EA::Exchange(m_entities, entityID, std::move(oldEntity));

      return isInserted;
    }

    // Replace entity to the changedEntity
    template<typename TEntity = Entity>
    constexpr bool Update(TEntity&& changedEntity, InsertionMode insertionMode = InsertionMode::Balanced) noexcept
      requires(EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed && std::is_convertible_v<TEntity, Entity>)
    {
      auto const entityID = GetEntityIDForCandidate(changedEntity);
      if (!EA::Contains(m_entities, entityID))
        return false;

      auto oldEntity = EA::Exchange(m_entities, entityID, std::forward<TEntity>(changedEntity));

      bool isInserted = false;
      switch (insertionMode)
      {
      case InsertionMode::Balanced:
        isInserted = m_tree.Update(entityID, EA::GetGeometry(oldEntity), EA::GetGeometry(m_entities, entityID), m_entities);
        break;

      case InsertionMode::ExistingLeaf:
      case InsertionMode::LowestLeaf:
        isInserted = m_tree.Update(entityID, EA::GetGeometry(oldEntity), EA::GetGeometry(m_entities, entityID), insertionMode);
        break;
      }

      if (!isInserted)
        EA::Exchange(m_entities, entityID, std::move(oldEntity));

      return isInserted;
    }

    // Batch update multiple entities
    // Accepted updatedEntities ranges:
    // - EntityKeyed: range of Entity (or convertible to Entity)
    // - Indexed (ContiguousIndex / StableIndex):
    //   * Sparse range of [EntityID, Entity] pairs/tuples
    //   * Full contiguous range of Entity (e.g., std::span<Entity const>, std::vector<Entity>) updating indices 0..size-1
    // Duplicate EntityIDs in the batch follow last-write-wins semantics.
    // Valid entries are applied even if some entries fail (missing ID or out-of-space when disallowed);
    // failed entries keep their previous state in both m_tree and m_entities.
    // Returns TOrthoTreeCore::UpdateResult containing any failed EntityIDs (convertible to bool for success check).
    template<typename TUpdateRange, typename TExecMode = SeqExec>
    constexpr auto Update(TUpdateRange&& updatedEntities, TExecMode execMode = {}) noexcept
      requires(
        std::ranges::input_range<TUpdateRange> &&
        !std::same_as<std::remove_cvref_t<TUpdateRange>, EntityID> &&
        !std::convertible_to<TUpdateRange, Entity> &&
        (std::same_as<std::remove_cvref_t<TExecMode>, SeqExec> || std::same_as<std::remove_cvref_t<TExecMode>, ParExec>))
    {
      using UpdateResult = typename TOrthoTreeCore::UpdateResult;
      using RawRangeT = std::remove_cvref_t<TUpdateRange>;
      using ValueT = std::remove_cvref_t<std::ranges::range_value_t<TUpdateRange>>;

      if constexpr (std::ranges::sized_range<TUpdateRange>)
      {
        if (std::ranges::empty(updatedEntities))
          return UpdateResult{};
      }

      constexpr bool CAN_MOVE_ELEMENTS =
        !std::is_lvalue_reference_v<TUpdateRange> && !std::is_const_v<std::remove_reference_t<TUpdateRange>> && !std::ranges::view<RawRangeT>;

      if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
      {
        auto applyKeyed = [&](auto&& range, auto&& canMoveFlag) noexcept -> UpdateResult {
          constexpr bool MOVE_ELEMS = std::decay_t<decltype(canMoveFlag)>::value;
          auto result = m_tree.Update(range, m_entities, execMode);

          for (auto&& entity : range)
          {
            auto const id = GetEntityIDForCandidate(entity);
            if ((!result.failedEntities.empty() && result.failedEntities.contains(id)) || !EA::Contains(m_entities, id))
              continue;

            if constexpr (MOVE_ELEMS)
              EA::Exchange(m_entities, id, std::move(entity));
            else
              EA::Exchange(m_entities, id, entity);
          }

          return result;
        };

        if constexpr (std::ranges::forward_range<TUpdateRange>)
        {
          return applyKeyed(updatedEntities, std::bool_constant<CAN_MOVE_ELEMENTS>{});
        }
        else
        {
          auto materialized = std::vector<ValueT>{};
          for (auto&& item : updatedEntities)
            materialized.emplace_back(std::forward<decltype(item)>(item));
          if (materialized.empty())
            return UpdateResult{};
          return applyKeyed(materialized, std::true_type{});
        }
      }
      else
      {
        constexpr bool IS_CONTIGUOUS_ENTITY_RANGE = std::ranges::contiguous_range<TUpdateRange> && std::convertible_to<ValueT, Entity>;
        if constexpr (IS_CONTIGUOUS_ENTITY_RANGE)
        {
          auto result = m_tree.Update(updatedEntities, m_entities, execMode);

          auto const commitCount = std::min<std::size_t>(std::ranges::size(updatedEntities), EA::GetEntityCount(m_entities));
          auto* dataPtr = std::ranges::data(updatedEntities);
          for (std::size_t i = 0; i < commitCount; ++i)
          {
            auto const id = static_cast<EntityID>(i);
            if ((!result.failedEntities.empty() && result.failedEntities.contains(id)) || !EA::Contains(m_entities, id))
              continue;

            if constexpr (CAN_MOVE_ELEMENTS)
              EA::Exchange(m_entities, id, std::move(dataPtr[i]));
            else
              EA::Exchange(m_entities, id, dataPtr[i]);
          }

          return result;
        }
        else
        {
          auto applySparseIndexed = [&](auto&& range, auto&& canMoveFlag) noexcept -> UpdateResult {
            constexpr bool MOVE_ELEMS = std::decay_t<decltype(canMoveFlag)>::value;
            using ElemT = std::remove_cvref_t<std::ranges::range_value_t<decltype(range)>>;

            auto result = [&]() noexcept -> UpdateResult {
              if constexpr (requires(ElemT const& v) {
                              { v.first } -> std::convertible_to<EntityID>;
                              { v.second } -> std::convertible_to<typename EA::Geometry>;
                            })
              {
                return m_tree.Update(range, m_entities, execMode);
              }
              else if constexpr (std::same_as<Entity, typename EA::Geometry>)
              {
                return m_tree.Update(range, m_entities, execMode);
              }
              else
              {
                auto treeInputs = std::vector<std::pair<EntityID, typename EA::Geometry>>{};
                if constexpr (std::ranges::sized_range<decltype(range)>)
                  treeInputs.reserve(std::ranges::size(range));
                for (auto const& item : range)
                {
                  auto const& [rawId, entityVal] = item;
                  treeInputs.emplace_back(static_cast<EntityID>(rawId), EA::GetGeometry(entityVal));
                }
                return m_tree.Update(treeInputs, m_entities, execMode);
              }
            }();

            for (auto&& item : range)
            {
              auto&& [rawId, entityVal] = item;
              auto const id = static_cast<EntityID>(rawId);
              if ((!result.failedEntities.empty() && result.failedEntities.contains(id)) || !EA::Contains(m_entities, id))
                continue;

              if constexpr (MOVE_ELEMS)
                EA::Exchange(m_entities, id, std::move(entityVal));
              else
                EA::Exchange(m_entities, id, entityVal);
            }

            return result;
          };

          if constexpr (std::ranges::forward_range<TUpdateRange>)
          {
            return applySparseIndexed(updatedEntities, std::bool_constant<CAN_MOVE_ELEMENTS>{});
          }
          else
          {
            auto materialized = std::vector<ValueT>{};
            for (auto&& item : updatedEntities)
              materialized.emplace_back(std::forward<decltype(item)>(item));
            if (materialized.empty())
              return UpdateResult{};
            return applySparseIndexed(materialized, std::true_type{});
          }
        }
      }
    }

    // Erase entity by ID
    bool Erase(EntityID entityID) noexcept
    {
      if (!EA::Contains(m_entities, entityID))
        return false;

      bool const isErased = [&]() noexcept {
        if constexpr (CONFIG::USE_REVERSE_MAPPING)
          return m_tree.Erase(entityID);
        else
          return m_tree.Erase(entityID, EA::GetGeometry(m_entities, entityID));
      }();
      if (!isErased)
        return false;

      EA::Erase(m_entities, entityID);
      return true;
    }

    // Clear the tree: remove all node and entity.
    void Clear() noexcept
    {
      if constexpr (requires { m_tree.Clear(); })
        m_tree.Clear();
      else
        m_tree = TOrthoTreeCore{};
      EA::Clear(m_entities);
    }

    // Reset the tree: Same as clear but also reset the handled domain
    void Reset() noexcept
    {
      if constexpr (requires { m_tree.Reset(); })
        m_tree.Reset();
      else
        m_tree = TOrthoTreeCore{};
      EA::Clear(m_entities);
    }

    template<typename TExecMode = SeqExec>
    void Move(TVector const& moveVector, TExecMode execMode = SEQ_EXEC) noexcept
    {
      m_tree.Move(moveVector, execMode);

      ORTHOTREE_EXEC_POL_DEF(ep); // GCC 11.3
      std::for_each(ORTHOTREE_EXEC_POL_ADD(ep) m_entities.begin(), m_entities.end(), [&moveVector](auto& entity) {
        if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
        {
          EA::SetGeometry(entity, GA::Add(EA::GetGeometry(entity), moveVector));
        }
        else
        {
          auto box = EA::GetGeometry(entity);
          GA::MoveBox(box, moveVector);
          EA::SetGeometry(entity, box);
        }
      });
    }

    // Collect all entity ID in breadth-first traverse order
    std::vector<EntityID> GetEntitiesBreadthFirst() const noexcept { return m_tree.GetEntitiesBreadthFirst(); }

    // Collect all entity ID in depth-first traverse order
    std::vector<EntityID> GetEntitiesDepthFirst() const noexcept { return m_tree.GetEntitiesDepthFirst(); }

    // Visit entities in breadth first order
    template<typename TProcedure>
    constexpr void TraverseEntitiesBreadthFirst(TProcedure&& procedure) const noexcept
    {
      m_tree.TraverseEntitiesBreadthFirst(std::forward<TProcedure>(procedure));
    }

    // Visit entities in depth first order
    template<typename TProcedure>
    constexpr void TraverseEntitiesDepthFirst(TProcedure&& procedure) const noexcept
    {
      m_tree.TraverseEntitiesDepthFirst(std::forward<TProcedure>(procedure));
    }

    // Visit entities in priority order
    template<typename TProcedure, typename TPriorityCalculator>
    constexpr void TraverseEntitiesByPriority(TProcedure&& procedure, TPriorityCalculator&& priorityCalculator) const noexcept
    {
      m_tree.TraverseEntitiesByPriority(std::forward<TProcedure>(procedure), std::forward<TPriorityCalculator>(priorityCalculator));
    }

    // Pick search
    //
    // Accepted tester signatures (same as OrthoTreeQueryBase::PickSearch):
    // * bool(EntityID)
    // * bool(EntityID, TVector&)
    // * bool(Entity)
    // * bool(Entity, TVector&)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PickSearch(TVector const& pickPoint, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const noexcept
    {
      return m_tree.PickSearch(pickPoint, m_entities, tolerance, std::forward<TTester>(tester));
    }

    // Range search
    //
    // Accepted tester signatures (same as OrthoTreeQueryBase::RangeSearch):
    // * bool(EntityID)
    // * bool(EntityID, TVector&)
    // * bool(Entity)
    // * bool(Entity, TVector&)
    template<typename TTester = std::monostate>
    std::vector<EntityID> RangeSearch(
      TBox const& range, RangeSearchMode rangeSearchMode = RangeSearchMode::Inside, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const noexcept
    {
      return m_tree.RangeSearch(range, m_entities, rangeSearchMode, tolerance, std::forward<TTester>(tester));
    }

    // Hyperplane segmentation, get all elements in positive side (Plane equation: dotProduct(planeNormal, point) = distanceOfOrigo)
    //
    // Accepted tester signatures (same as OrthoTreeQueryBase::PlanePositiveSegmentation):
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlanePositiveSegmentation(
      TScalar distanceOfOrigo, TVector const& planeNormal, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const noexcept
    {
      return m_tree.PlanePositiveSegmentation(distanceOfOrigo, planeNormal, m_entities, tolerance, std::forward<TTester>(tester));
    }

    // Hyperplane segmentation, get all elements in positive side (Plane equation: dotProduct(planeNormal, point) = distanceOfOrigo)
    //
    // Accepted tester signatures (same as OrthoTreeQueryBase::PlanePositiveSegmentation):
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlanePositiveSegmentation(TPlane const& plane, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const noexcept
    {
      return m_tree.PlanePositiveSegmentation(plane, m_entities, tolerance, std::forward<TTester>(tester));
    }

    // Hyperplane segmentation, get all elements in positive side (Plane equation: dotProduct(planeNormal, point) = distanceOfOrigo)
    //
    // Accepted tester signatures (same as OrthoTreeQueryBase::FrustumCulling):
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> FrustumCulling(
      std::span<TPlane const> const& boundaryPlanes, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const noexcept
    {
      return m_tree.FrustumCulling(boundaryPlanes, m_entities, tolerance, std::forward<TTester>(tester));
    }

    using FrustumCondition = TOrthoTreeCore::FrustumCondition;
    using RangeCondition = TOrthoTreeCore::RangeCondition;
    using PlaneIntersectionCondition = TOrthoTreeCore::PlaneIntersectionCondition;
    using EntityIDCondition = TOrthoTreeCore::EntityIDCondition;
    using EntityCondition = TOrthoTreeCore::EntityCondition;

    static constexpr QueryCondition ByWithin(TBox const& range) noexcept { return TOrthoTreeCore::ByWithin(range); }
    static constexpr QueryCondition ByOverlaps(TBox const& range) noexcept { return TOrthoTreeCore::ByOverlaps(range); }
    static QueryCondition ByInFrustum(std::vector<std::pair<TPlane, bool>> boundaryPlanes) noexcept
    {
      return TOrthoTreeCore::ByInFrustum(std::move(boundaryPlanes));
    }
    static constexpr QueryCondition ByIntersecting(TPlane const& plane, TFloatScalar tolerance = GA::BASE_TOLERANCE) noexcept
    {
      return TOrthoTreeCore::ByIntersecting(plane, tolerance);
    }
    template<typename TPredicate>
      requires requires(TPredicate&& pred) { TOrthoTreeCore::BySatisfies(std::forward<TPredicate>(pred)); }
    static QueryCondition BySatisfies(TPredicate&& condition) noexcept
    {
      return TOrthoTreeCore::BySatisfies(std::forward<TPredicate>(condition));
    }

    // Complex query with multiple conditions. The conditions are combined with logical AND by default, but can be switched to OR by template parameter.
    // See the By* functions and the `FrustumCondition`/ `RangeCondition` / `PlaneIntersectionCondition`/ `EntityIDCondition`/ `EntityCondition` for the accepted condition signatures.
    template<LogicalOperator OP = LogicalOperator::And>
    std::vector<EntityID> Query(auto const& conditions, TFloatScalar tolerance = GA::BASE_TOLERANCE) const noexcept
    {
      return m_tree.template Query<OP>(conditions, m_entities, tolerance);
    }

    // K Nearest Neighbor
    //
    // Accepted entityDistanceFn signatures (same as OrthoTreeQueryBase::GetNearestNeighbors):
    // * bool(EntityID)
    // * bool(EntityID, TVector)
    // * bool(Entity)
    // * bool(Entity, TVector)
    // * std::optional<TScalar>(EntityID)
    // * std::optional<TScalar>(EntityID, TVector)
    // * std::optional<TScalar>(Entity)
    // * std::optional<TScalar>(Entity, TVector)
    template<bool SHOULD_SORT_ENTITIES_BY_DISTANCE = true, typename TTester = std::monostate>
    std::vector<EntityID> GetNearestNeighbors(
      TVector const& pt,
      std::size_t k,
      TScalar maxDistanceWithin = std::numeric_limits<TScalar>::max(),
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TTester&& entityDistanceFn = {}) const noexcept
    {
      return m_tree.template GetNearestNeighbors<SHOULD_SORT_ENTITIES_BY_DISTANCE>(
        pt, k, maxDistanceWithin, m_entities, tolerance, std::forward<TTester>(entityDistanceFn));
    }

  public: // Collision detection
    using FCollisionDetector = typename TOrthoTreeCore::FCollisionDetector;

    // Collision detection between the contained elements
    template<typename TExecMode = SeqExec, typename TCollisionDetector = std::optional<FCollisionDetector>>
      requires(TOrthoTreeCore::template IS_EXEC_MODE_V<TExecMode> && TOrthoTreeCore::template IS_COLLISION_DETECTOR_ARG_V<TCollisionDetector>)
    std::vector<std::pair<EntityID, EntityID>> CollisionDetection(
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TCollisionDetector const& collisionDetector = std::nullopt,
      TExecMode execMode = {}) const noexcept
    {
      return m_tree.template CollisionDetection<TExecMode>(m_entities, collisionDetector, tolerance, execMode);
    }

    // Collision detection between the contained elements with explicit execution mode
    template<typename TExecMode>
      requires(TOrthoTreeCore::template IS_EXEC_MODE_V<TExecMode>)
    std::vector<std::pair<EntityID, EntityID>> CollisionDetection(TFloatScalar tolerance, TExecMode execMode) const noexcept
    {
      return m_tree.template CollisionDetection<TExecMode>(m_entities, tolerance, execMode);
    }

    // Collision detection with another tree
    template<typename TExecMode = SeqExec, typename TCollisionDetector = std::optional<FCollisionDetector>>
      requires(TOrthoTreeCore::template IS_EXEC_MODE_V<TExecMode> && TOrthoTreeCore::template IS_COLLISION_DETECTOR_ARG_V<TCollisionDetector>)
    std::vector<std::pair<EntityID, EntityID>> CollisionDetection(
      OrthoTreeManaged const& otherTree,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TCollisionDetector const& collisionDetector = std::nullopt,
      TExecMode execMode = {}) const noexcept
    {
      return m_tree.template CollisionDetection<TExecMode>(m_tree, m_entities, otherTree.m_tree, otherTree.m_entities, tolerance, collisionDetector, execMode);
    }

    // Collision detection with another tree with explicit execution mode
    template<typename TExecMode>
      requires(TOrthoTreeCore::template IS_EXEC_MODE_V<TExecMode>)
    std::vector<std::pair<EntityID, EntityID>> CollisionDetection(
      OrthoTreeManaged const& otherTree, TFloatScalar tolerance, TExecMode execMode) const noexcept
    {
      return m_tree.template CollisionDetection<TExecMode>(m_tree, m_entities, otherTree.m_tree, otherTree.m_entities, tolerance, execMode);
    }

    // Collision detection between trees
    template<typename TExecMode = SeqExec, typename TCollisionDetector = std::optional<FCollisionDetector>>
      requires(TOrthoTreeCore::template IS_EXEC_MODE_V<TExecMode> && TOrthoTreeCore::template IS_COLLISION_DETECTOR_ARG_V<TCollisionDetector>)
    static std::vector<std::pair<EntityID, EntityID>> CollisionDetection(
      OrthoTreeManaged const& leftTree,
      OrthoTreeManaged const& rightTree,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TCollisionDetector const& collisionDetector = std::nullopt,
      TExecMode execMode = {}) noexcept
    {
      return leftTree.template CollisionDetection<TExecMode>(rightTree, tolerance, collisionDetector, execMode);
    }

    // Collision detection between trees with explicit execution mode
    template<typename TExecMode>
      requires(TOrthoTreeCore::template IS_EXEC_MODE_V<TExecMode>)
    static std::vector<std::pair<EntityID, EntityID>> CollisionDetection(
      OrthoTreeManaged const& leftTree, OrthoTreeManaged const& rightTree, TFloatScalar tolerance, TExecMode execMode) noexcept
    {
      return leftTree.template CollisionDetection<TExecMode>(rightTree, tolerance, execMode);
    }


  public: // Ray intersection
    // Get all entities that are intersected by the ray in order
    //
    // Accepted entity ray-hit tester signatures (same as OrthoTreeQueryBase::RayIntersectedAll/First):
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
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TFloatScalar toleranceIncrement = {},
      TScalar maxDistance = std::numeric_limits<TScalar>::max(),
      TEntityRayHitTester&& entityHitTester = {}) const noexcept
    {
      return m_tree.template RayIntersectedAll<SHOULD_SORT_ENTITIES_BY_DISTANCE>(
        rayBasePoint, rayHeading, m_entities, tolerance, toleranceIncrement, maxDistance, std::forward<TEntityRayHitTester>(entityHitTester));
    }

    // Get all entities that are intersected by the ray in order
    //
    // Accepted entity ray-hit tester signatures (same as OrthoTreeQueryBase::RayIntersectedAll/First):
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
      TRay const& ray,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TFloatScalar toleranceIncrement = {},
      TScalar maxDistance = std::numeric_limits<TScalar>::max(),
      TEntityRayHitTester&& entityHitTester = {}) const noexcept
    {
      return m_tree.template RayIntersectedAll<SHOULD_SORT_ENTITIES_BY_DISTANCE>(
        GA::GetRayOrigin(ray),
        GA::GetRayDirection(ray),
        m_entities,
        tolerance,
        toleranceIncrement,
        maxDistance,
        std::forward<TEntityRayHitTester>(entityHitTester));
    }

    // Get first entities that hit by the ray
    //
    // Accepted entity ray-hit tester signatures (same as OrthoTreeQueryBase::RayIntersectedAll/First):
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
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TFloatScalar toleranceIncrement = {},
      TScalar maxDistance = std::numeric_limits<TScalar>::max(),
      TEntityRayHitTester&& entityHitTester = {}) const noexcept
    {
      return m_tree.RayIntersectedFirst(
        rayBasePoint, rayHeading, m_entities, tolerance, toleranceIncrement, maxDistance, std::forward<TEntityRayHitTester>(entityHitTester));
    }

    // Get first entities that hit by the ray
    //
    // Accepted entity ray-hit tester signatures (same as OrthoTreeQueryBase::RayIntersectedAll/First):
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
      TRay const& ray,
      TFloatScalar tolerance = GA::BASE_TOLERANCE,
      TFloatScalar toleranceIncrement = {},
      TScalar maxDistance = std::numeric_limits<TScalar>::max(),
      TEntityRayHitTester&& entityHitTester = {}) const noexcept
    {
      return m_tree.RayIntersectedFirst(
        GA::GetRayOrigin(ray),
        GA::GetRayDirection(ray),
        m_entities,
        tolerance,
        toleranceIncrement,
        maxDistance,
        std::forward<TEntityRayHitTester>(entityHitTester));
    }

  public: // Plane
    // Hyperplane intersection (Plane equation: dotProduct(planeNormal, point) = distanceOfOrigo)
    //
    // Accepted tester signatures (same as OrthoTreeQueryBase::PlaneSearch):
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlaneSearch(
      TScalar distanceOfOrigo, TVector const& planeNormal, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const noexcept
    {
      return m_tree.PlaneSearch(distanceOfOrigo, planeNormal, m_entities, tolerance, std::forward<TTester>(tester));
    }

    // Hyperplane intersection using built-in plane
    //
    // Accepted tester signatures (same as OrthoTreeQueryBase::PlaneSearch):
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlaneSearch(TPlane const& plane, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const noexcept
    {
      return m_tree.PlaneSearch(plane, m_entities, tolerance, std::forward<TTester>(tester));
    }

    // Hyperplane intersection using built-in plane
    //
    // Accepted tester signatures (same as OrthoTreeQueryBase::PlaneSearch):
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlaneIntersection(
      TScalar distanceOfOrigo, TVector const& planeNormal, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const noexcept
    {
      return m_tree.PlaneSearch(distanceOfOrigo, planeNormal, m_entities, tolerance, std::forward<TTester>(tester));
    }

    // Hyperplane intersection using built-in plane
    //
    // Accepted tester signatures (same as OrthoTreeQueryBase::PlaneSearch):
    // * bool(EntityID)
    // * bool(EntityID, TScalar, TVector)
    // * bool(Entity)
    // * bool(Entity, TScalar, TVector)
    template<typename TTester = std::monostate>
    std::vector<EntityID> PlaneIntersection(TPlane const& plane, TFloatScalar tolerance = GA::BASE_TOLERANCE, TTester&& tester = {}) const noexcept
    {
      return m_tree.PlaneSearch(plane, m_entities, tolerance, std::forward<TTester>(tester));
    }
  };
} // namespace OrthoTree
