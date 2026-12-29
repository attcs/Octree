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

#include "../detail/bitset_arithmetic.h"
#include "../detail/common.h"
#include "../detail/inplace_vector.h"
#include "../detail/memory_resource.h"
#include "../detail/partitioning.h"
#include "../detail/sequence_view.h"
#include "../detail/si_morton.h"
#include "../detail/si_mortongrid.h"
#include "../detail/zip_view.h"

#include "configuration.h"
#include "entity_adapter.h"
#include "ot_base.h"
#include "types.h"


#include <algorithm>
#include <bit>
#include <cassert>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <ranges>
#include <set>
#include <span>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>


namespace OrthoTree
{
  namespace detail
  {
    template<typename T>
    struct SentinelMortonHash
    {
      std::size_t operator()(T code) const noexcept
      {
        if constexpr (std::is_integral_v<T> && sizeof(T) == 8)
        {
          if constexpr (sizeof(std::size_t) == 4)
          {
            uint32_t lo = static_cast<uint32_t>(code);
            uint32_t hi = static_cast<uint32_t>(code >> 32);
            uint32_t folded = lo ^ hi;
            folded ^= folded >> 16;
            folded *= 0x45d9f3bU;
            folded ^= folded >> 16;
            return static_cast<std::size_t>(folded);
          }
          else
          {
            auto x = static_cast<uint64_t>(code);
            x ^= x >> 30;
            x *= 0xbf58476d1ce4e5b9ULL;
            x ^= x >> 27;
            x *= 0x94d049bb133111ebULL;
            return static_cast<std::size_t>(x ^ (x >> 31));
          }
        }
        else if constexpr (std::is_integral_v<T> && sizeof(T) == 4)
        {
          auto x = static_cast<uint32_t>(code);
          x = ((x >> 16) ^ x) * 0x45d9f3bU;
          x = ((x >> 16) ^ x) * 0x45d9f3bU;
          x = (x >> 16) ^ x;
          return static_cast<std::size_t>(x);
        }
        else
        {
          return std::hash<T>{}(code);
        }
      }
    };

    template<std::size_t CHILD_NO, typename NodeID, typename ChildID, typename EntityID, typename Geometry, typename TFloatGA = void>
    class OrthoTreeNodeData
    {
    private:
      constexpr static auto IS_SPARSE_CHILDREN_CONTAINER = CHILD_NO > 8;

      constexpr static bool IS_BITSET_BASED_FLAGS = CHILD_NO > 64;
      using ChildFlags = std::conditional_t<(CHILD_NO > 32), uint64_t, std::conditional_t<(CHILD_NO > 8), uint32_t, uint8_t>>;
      using ChildIndex = std::conditional_t<IS_BITSET_BASED_FLAGS, std::vector<std::size_t>, ChildFlags>;

    public:
      using ChildContainer = std::conditional_t<IS_SPARSE_CHILDREN_CONTAINER, typename std::vector<NodeID>, detail::inplace_vector<NodeID, CHILD_NO>>;
      using EntityContainer = detail::MemoryResource<EntityID>::MemorySegment;

    private:
      ChildIndex m_childIndex = {};
      ChildContainer m_children = {};
      EntityContainer m_entities = {};

      Geometry m_geometry;

    private:
      static constexpr uint32_t SERIALIZED_VERSION_ID = 0;

      template<typename TArchive, std::size_t CHILD_NO2, typename NodeID2, typename ChildID2, typename EntityID2, typename Geometry2, typename TFloatGA2>
      friend void serialize(TArchive& ar, OrthoTreeNodeData<CHILD_NO2, NodeID2, ChildID2, EntityID2, Geometry2, TFloatGA2>& node);

      template<typename TArchive, typename T, typename TNodes>
      friend void serialize(TArchive& ar, MemoryResource<T>& memoryResource, TNodes& nodes);

    public:
      explicit constexpr OrthoTreeNodeData() noexcept = default;

      constexpr Geometry const& GetGeometry() const noexcept { return m_geometry; }
      constexpr Geometry& GetGeometry() noexcept { return m_geometry; }

      void Clear() noexcept
      {
        m_childIndex = {};
        m_entities = {};
        m_children = {};
      }

    public: // Entity handling
      constexpr auto const& GetEntities() const noexcept { return m_entities.segment; }

      constexpr auto& GetEntities() noexcept { return m_entities.segment; }

      constexpr std::size_t GetEntitiesSize() const noexcept { return m_entities.segment.size(); }

      constexpr bool IsEntitiesEmpty() const noexcept { return m_entities.segment.empty(); }

      constexpr bool ContainsEntity(EntityID entityID) const noexcept
      {
        return std::find(m_entities.segment.begin(), m_entities.segment.end(), entityID) != m_entities.segment.end();
      }

      constexpr void ReplaceEntities(std::span<EntityID> entities) noexcept { m_entities.segment = std::move(entities); }

      constexpr bool RemoveEntity(EntityID entityID) noexcept
      {
        auto const endIteratorAfterRemove = std::remove(m_entities.segment.begin(), m_entities.segment.end(), entityID);
        if (endIteratorAfterRemove == m_entities.segment.end())
          return false; // id was not registered previously.

        // segment size decrease is handled by the memory resource
        return true;
      }

      constexpr void DecreaseEntityIDs([[maybe_unused]] EntityID removedEntityID) noexcept
      {
        if constexpr (std::is_integral_v<EntityID>)
        {
          for (auto& id : m_entities.segment)
            id -= removedEntityID < id;
        }
      }

      EntityContainer& GetEntitySegment() noexcept { return m_entities; }
      EntityContainer const& GetEntitySegment() const noexcept { return m_entities; }

    public: // Child handling
      constexpr void LinkChild(ChildID childID, NodeID nodeID) noexcept
      {
        std::size_t elementID = 0;
        bool shouldOverwrite = false;
        if constexpr (IS_BITSET_BASED_FLAGS)
        {
          auto const it = std::ranges::lower_bound(m_childIndex, static_cast<std::size_t>(childID));
          elementID = std::distance(m_childIndex.begin(), it);
          shouldOverwrite = elementID < m_childIndex.size() && m_childIndex[elementID] == childID;
          if (!shouldOverwrite)
            m_childIndex.insert(it, static_cast<std::size_t>(childID));
        }
        else
        {
          ChildFlags const childFlag = (ChildFlags{ 1 } << childID);
          ChildFlags const childMask = childFlag - ChildFlags{ 1 };
          elementID = std::popcount(ChildFlags(m_childIndex & childMask));
          shouldOverwrite = m_childIndex & childFlag;
          m_childIndex |= childFlag;
        }

        if (shouldOverwrite)
          m_children[elementID] = nodeID;
        else
          m_children.insert(m_children.begin() + elementID, nodeID);
      }

      constexpr NodeID GetChild(ChildID childID) noexcept
      {
        std::size_t elementID = 0;
        if constexpr (IS_BITSET_BASED_FLAGS)
        {
          auto const it = std::ranges::lower_bound(m_childIndex, static_cast<std::size_t>(childID));
          elementID = std::distance(m_childIndex.begin(), it);
        }
        else
        {
          ChildFlags const childFlag = (ChildFlags{ 1 } << childID);
          ChildFlags const childMask = childFlag - ChildFlags{ 1 };
          elementID = std::popcount(ChildFlags(m_childIndex & childMask));
        }

        return m_children[elementID];
      }

      constexpr bool HasChild(ChildID childID) const noexcept
      {
        if constexpr (IS_BITSET_BASED_FLAGS)
        {
          return std::ranges::binary_search(m_childIndex, static_cast<std::size_t>(childID));
        }
        else
        {
          return m_childIndex & (ChildFlags{ 1 } << childID);
        }
      }

      constexpr void UnlinkChild(ChildID childID) noexcept
      {
        std::size_t elementID = 0;
        if constexpr (IS_BITSET_BASED_FLAGS)
        {
          auto const it = std::ranges::lower_bound(m_childIndex, static_cast<std::size_t>(childID));
          elementID = std::distance(m_childIndex.begin(), it);
          m_childIndex.erase(it);
        }
        else
        {
          static_assert(std::unsigned_integral<ChildFlags>, "Incompatible type!");

          ChildFlags const childFlag = (ChildFlags{ 1 } << childID);
          ChildFlags const childMask = childFlag - ChildFlags{ 1 };
          elementID = std::popcount(ChildFlags(m_childIndex & childMask));
          m_childIndex &= ~childFlag;
        }

        m_children.erase(m_children.begin() + elementID);
      }

      constexpr bool IsAnyChildExist() const noexcept { return !m_children.empty(); }

      constexpr auto const& GetChildren() const noexcept { return m_children; }
    };
  } // namespace detail


  // Non-owning ortho-tree with dynamic storage for changing datasets.
  template<typename TEntityAdapter, typename TGeometryAdapter, typename TConfiguration>
  class DynamicHashOrthoTreeCore : public OrthoTreeCoreBase<TEntityAdapter, TGeometryAdapter, TConfiguration>
  {
  public:
    using Base = OrthoTreeCoreBase<TEntityAdapter, TGeometryAdapter, TConfiguration>;
    ORTHOTREE_DEPENDENT_TYPES(Base);

  public:
    using SI = typename Base::SI;

    using NodeID = typename SI::NodeID;
    using NodeIDCR = typename SI::NodeIDCR;

  private:
    static_assert(std::is_trivially_copyable_v<EntityID>, "EntityID must be trivially copyable!");

    using NodeGeometry = std::conditional_t<CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None, std::monostate, typename Base::NodeGeometry>;

    using Node = detail::OrthoTreeNodeData<SI::CHILD_NO, NodeID, typename SI::ChildID, EntityID, NodeGeometry, FloatGA>;

    template<typename TData>
    using LinearNodeContainer = typename CONFIG::template UMapNodeContainer<NodeID, TData, detail::SentinelMortonHash<NodeID>>;

    template<typename TData>
    using NonLinearNodeContainer = typename CONFIG::template MapNodeContainer<NodeID, TData, bitset_arithmetic_compare>;

    template<typename TData>
    using NodeContainer = typename std::conditional_t<SI::IS_LINEAR_TREE, LinearNodeContainer<TData>, NonLinearNodeContainer<TData>>;

    using ReverseMapType = std::conditional_t<
      EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed,
      typename CONFIG::template ReverseMapKeyed<EntityID, NodeID, typename EA::Hash>,
      typename CONFIG::template ReverseMapIndexed<NodeID>>;
    using ReverseMap = std::conditional_t<CONFIG::USE_REVERSE_MAPPING, ReverseMapType, std::monostate>;

    using NodeValueType = std::pair<NodeID, Node>;
    using MutableNodeValue = std::decay_t<typename NodeContainer<Node>::value_type>*;

  public:
    using NodeValue = std::decay_t<typename NodeContainer<Node>::value_type> const*;

  private: // Member variables
    NodeContainer<Node> m_nodes;
    ReverseMap m_reverseMap;

    detail::MortonGridSpaceIndexing<GA, CONFIG::ALLOW_OUT_OF_SPACE_INSERTION, CONFIG::LOOSE_FACTOR, CONFIG::MAX_ALLOWED_DEPTH_ID> m_spaceIndexing;
    detail::MemoryResource<EntityID> m_memoryResource;

  private: // Serialization
    static constexpr uint32_t SERIALIZED_VERSION_ID = 0;

    template<typename TArchive, typename TEntityAdapter_, typename TGeometryAdapter_, typename TConfiguration_>
    friend void serialize(TArchive& ar, DynamicHashOrthoTreeCore<TEntityAdapter_, TGeometryAdapter_, TConfiguration_>& core);

  public: // Constructors
    // Default constructor. Requires InitBase call before usage.
    constexpr DynamicHashOrthoTreeCore() = default;

    constexpr DynamicHashOrthoTreeCore(DynamicHashOrthoTreeCore&&) = default;
    constexpr DynamicHashOrthoTreeCore& operator=(DynamicHashOrthoTreeCore&&) = default;

    // Initialize the base octree structure
    constexpr DynamicHashOrthoTreeCore(
      TBox const& boxSpace,
      depth_t maxDepthID,
      std::size_t maxElementNo = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      std::size_t estimatedEntityNo = detail::MemoryResource<EntityID>::DEFAULT_PAGE_SIZE)
    {
      InitBase(detail::ConvertBox<FloatGA, GA>(boxSpace), maxDepthID, maxElementNo, estimatedEntityNo);
    }

    // Initialize the base octree structure with entity collection
    template<typename TExecMode = SeqExec>
    explicit DynamicHashOrthoTreeCore(
      EntityContainerView entities,
      std::optional<depth_t> maxDepthIDIn = std::nullopt,
      std::optional<TBox> boxSpaceOptional = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {})
    {
      [[maybe_unused]] auto isSuccessfullyInsertedAllElements =
        Create(entities, maxDepthIDIn, std::move(boxSpaceOptional), maxElementNoInNode, execMode);
      assert(isSuccessfullyInsertedAllElements);
    }

    // Initialize the base octree structure with entity collection and parallel tree-building option
    template<typename TExecMode>
    DynamicHashOrthoTreeCore(
      TExecMode execMode,
      EntityContainerView entities,
      std::optional<depth_t> maxDepthIDIn = std::nullopt,
      std::optional<TBox> boxSpaceOptional = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES)
    {
      [[maybe_unused]] auto isSuccessfullyInsertedAllElements =
        Create(entities, maxDepthIDIn, std::move(boxSpaceOptional), maxElementNoInNode, execMode);
      assert(isSuccessfullyInsertedAllElements);
    }

    DynamicHashOrthoTreeCore(DynamicHashOrthoTreeCore const& other)
    : Base(other)
    , m_nodes(other.m_nodes)
    , m_reverseMap(other.m_reverseMap)
    , m_spaceIndexing(other.m_spaceIndexing)
    {
      auto segments = std::vector<typename detail::MemoryResource<EntityID>::MemorySegment*>(m_nodes.size());
      std::size_t i = 0;
      for (auto& [key, node] : m_nodes)
      {
        segments[i] = &node.GetEntitySegment();
        ++i;
      }
      other.m_memoryResource.Clone(m_memoryResource, segments);
    }

    DynamicHashOrthoTreeCore& operator=(DynamicHashOrthoTreeCore const& other)
    {
      if (this == &other)
        return *this;

      Base::operator=(other);

      m_nodes = other.m_nodes;
      m_reverseMap = other.m_reverseMap;
      m_spaceIndexing = other.m_spaceIndexing;

      // using MR = detail::MemoryResource<EntityID>;
      auto segments = std::vector<typename detail::MemoryResource<EntityID>::MemorySegment*>(m_nodes.size());
      std::size_t i = 0;
      for (auto& [key, node] : m_nodes)
      {
        segments[i] = &node.GetEntitySegment();
        ++i;
      }
      other.m_memoryResource.Clone(m_memoryResource, segments);
      return *this;
    }

  public:
    constexpr TBox GetBox() const noexcept
    {
      if (m_nodes.empty())
        return GA::MakeBox();

      auto box = GA::MakeBox();

      auto const& minPoint = [&]() -> decltype(auto) {
        if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
          return Base::GetTreeBoxNominalMinPoint();
        else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
        {
          auto const rootIt = m_nodes.find(GetRootNodeID());
          ORTHOTREE_CRASH_IF(rootIt == m_nodes.end(), "Root node does not exist!");
          return rootIt->second.GetGeometry();
        }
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

  private:
    MutableNodeValue GetMutableNodeValue(NodeIDCR nodeID) noexcept { return &(*m_nodes.find(nodeID)); }
    MutableNodeValue GetMutableRootNodeValue() noexcept { return GetMutableNodeValue(GetRootNodeID()); }

    // Node interface
#ifdef ORTHOTREE__PUBLIC_NODE_INTERFACE
  public:
#else
  protected:
#endif

    static NodeID GetRootNodeID() noexcept { return SI::GetRootKey(); }
    static NodeID GetNoneNodeID() noexcept { return SI::GetNoneKey(); }

    constexpr auto const& GetNodes() const noexcept { return m_nodes; }
    constexpr std::size_t GetNodeCount() const noexcept { return m_nodes.size(); }
    bool HasNode(NodeIDCR key) const noexcept { return m_nodes.contains(key); }
    auto const& GetNode(NodeIDCR key) const noexcept
    {
      auto const it = m_nodes.find(key);
      ORTHOTREE_CRASH_IF(it == m_nodes.end(), "Node does not exist!");
      return it->second;
    }

    NodeValue GetNodeValue(NodeIDCR nodeID) const noexcept { return &(*m_nodes.find(nodeID)); }
    NodeValue GetRootNodeValue() const noexcept
    {
      assert(
        m_nodes.contains(GetRootNodeID()) &&
        "Root node does not exist! Non-default Constructor, Init() or Create() must be called first to create root node.");
      return GetNodeValue(GetRootNodeID());
    }


    // Get EntityIDs of the node
    constexpr auto const& GetNodeEntities(NodeValue nodeValue) const noexcept { return nodeValue->second.GetEntities(); }

    // Get EntityIDs number of the node
    constexpr std::size_t GetNodeEntityCount(NodeValue nodeValue) const noexcept { return nodeValue->second.GetEntitiesSize(); }

    // Get Node min-point
    constexpr decltype(auto) GetNodeMinPoint(NodeValue nodeValue) const noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
      {
        if constexpr (CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
        {
          if (nodeValue->first == GetRootNodeID())
            return NodeVector(Base::GetTreeBoxRealMinPoint());
        }

        auto const nodeCenter = m_spaceIndexing.CalculateNodeCenter(nodeValue->first);
        auto const depthID = SI::GetDepthID(nodeValue->first);
        auto const& nodeHalfSize = Base::GetNodeSize(depthID + 1);

        return FloatGA::Subtract(nodeCenter, nodeHalfSize);
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
        return nodeValue->second.GetGeometry();
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
        return nodeValue->second.GetGeometry().minPoint;
      else
        static_assert(false, "Unsupported node geometry storage!");
    }

    // Get Node size
    constexpr decltype(auto) GetNodeSize(NodeValue nodeValue) const noexcept
    {
      auto const depthID = SI::GetDepthID(nodeValue->first);
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None || CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
        return Base::GetNodeSize(depthID);
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
        return nodeValue->second.GetGeometry().size;
      else
        static_assert(false, "Unsupported node geometry storage!");
    }

    // Get Child Node IDs
    constexpr decltype(auto) GetNodeChildren(NodeValue nodeValue) const noexcept { return nodeValue->second.GetChildren(); }

    // Get Node box
    constexpr NodeBox GetNodeBox(NodeValue nodeValue) const noexcept
    {
      auto const& minPoint = GetNodeMinPoint(nodeValue);
      return FloatGA::MakeBox(minPoint, FloatGA::Add(minPoint, GetNodeSize(nodeValue)));
    }

    // Is the node has any entity
    constexpr bool IsNodeEntitiesEmpty(NodeValue nodeValue) const noexcept { return nodeValue->second.IsEntitiesEmpty(); }

  protected:
    constexpr void AddNodeEntity(MutableNodeValue nodeValue, EntityID newEntity)
    {
      m_memoryResource.IncreaseSegment(nodeValue->second.GetEntitySegment(), 1);
      nodeValue->second.GetEntities().back() = std::move(newEntity);
      UpdateReverseMap(newEntity, nodeValue->first);
    }

    constexpr bool RemoveNodeEntity(Node& node, EntityID entity)
    {
      auto const isRemoved = node.RemoveEntity(entity);
      if (isRemoved)
        m_memoryResource.DecreaseSegment(node.GetEntitySegment(), 1);

      return isRemoved;
    }

    constexpr void ClearNodeEntities(Node& node)
    {
      auto& ms = node.GetEntitySegment();
      m_memoryResource.DecreaseSegment(ms, ms.segment.size());
    }

    constexpr void ResizeNodeEntities(Node& node, std::size_t size)
    {
      auto& ms = node.GetEntitySegment();
      m_memoryResource.DecreaseSegment(ms, ms.segment.size() - size);
    }

    constexpr void InitNodeGeometry([[maybe_unused]] auto* nodeValue) const noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
      {
        auto const nodeCenter = m_spaceIndexing.CalculateNodeCenter(nodeValue->first);
        auto const depthID = SI::GetDepthID(nodeValue->first);
        auto const& nodeHalfSize = Base::GetNodeSize(depthID + 1);

        nodeValue->second.GetGeometry() = FloatGA::Subtract(nodeCenter, nodeHalfSize);
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        nodeValue->second.GetGeometry() = NodeGeometry{
          .minPoint = FloatGA::MakePointFilled(std::numeric_limits<TFloatScalar>::max()),
          .size = FloatGA::MakePoint()
        };
      }
    }

    bool IsNodeGeometryInitialized(NodeGeometry const& nodeGeometry) const noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        auto& [minPoint, _] = nodeGeometry;
        return FloatGA::GetPointC(minPoint, 0) != std::numeric_limits<TFloatScalar>::max();
      }
      else
      {
        return true;
      }
    }

    constexpr NodeValueType CreateNode(NodeIDCR nodeID) const noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
      {
        return NodeValueType{ nodeID, Node() };
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint || CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        auto nodeValue = NodeValueType{ nodeID, Node() };
        InitNodeGeometry(&nodeValue);
        return nodeValue;
      }
      else
      {
        static_assert(false, "Unsupported node geometry storage!");
      }
    }

  private:
    constexpr void InitBase(
      NodeBox const& boxSpace,
      depth_t maxDepthID,
      std::size_t maxElementNo,
      std::size_t estimatedEntityNo = detail::MemoryResource<EntityID>::DEFAULT_PAGE_SIZE)
    {
      m_spaceIndexing =
        detail::MortonGridSpaceIndexing<GA, CONFIG::ALLOW_OUT_OF_SPACE_INSERTION, CONFIG::LOOSE_FACTOR, CONFIG::MAX_ALLOWED_DEPTH_ID>(maxDepthID, boxSpace);
      Base::InitBase(m_spaceIndexing.GetMinPoint(), m_spaceIndexing.GetSize(), maxDepthID, maxElementNo);

      ORTHOTREE_CRASH_IF(
        !m_nodes.empty(), "To build/setup/create the tree, use the Create() [recommended] or Init() function. If an already built tree is wanted to be reset, use the Reset() function before Init().");

      m_nodes.emplace(CreateNode(GetRootNodeID()));
      m_memoryResource.Init(estimatedEntityNo);
    }

  public: // Main service functions
    // Alternative creation mode (instead of Create), Init then Insert items into leafs one by one. NOT RECOMMENDED.
    constexpr void Init(
      TBox const& box,
      depth_t maxDepthID,
      std::size_t maxElementNo = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      std::size_t estimatedEntityNo = detail::MemoryResource<EntityID>::DEFAULT_PAGE_SIZE)
    {
      InitBase(detail::ConvertBox<FloatGA, GA>(box), maxDepthID, maxElementNo, estimatedEntityNo);
    }

  private: // Build
    using LocationIterator = typename detail::zip_view<std::vector<typename SI::Location>, std::span<EntityID>>::iterator;

    struct NodeProcessingData
    {
      NodeValueType NodeInstance;
      LocationIterator EndLocationIt;
    };
    template<bool ARE_LOCATIONS_SORTED>
    constexpr void ProcessNode(depth_t depthID, LocationIterator& locationIt, NodeProcessingData& nodeProcessingData)
    {
      auto& [node, endLocationIt] = nodeProcessingData;

      auto const subtreeEntityNo = detail::size(locationIt, endLocationIt);
      if (subtreeEntityNo == 0)
        return;

      auto nodeEntityNo = subtreeEntityNo;
      auto stuckedEndLocationIt = endLocationIt;
      if (subtreeEntityNo > Base::GetMaxElementNum() && depthID < Base::GetMaxDepthID())
      {
        auto const isNonRefinable = [depthID](auto const& location) {
          auto const d = location.GetFirst().GetDepthID();
          return d == depthID;
        };

        if constexpr (ARE_LOCATIONS_SORTED)
          stuckedEndLocationIt = std::partition_point(locationIt, endLocationIt, isNonRefinable);
        else
          stuckedEndLocationIt = std::partition(locationIt, endLocationIt, isNonRefinable);

        nodeEntityNo = std::size_t(std::distance(locationIt, stuckedEndLocationIt));
      }

      if (nodeEntityNo == 0)
        return;

      node.second.ReplaceEntities(std::span(locationIt.GetSecond(), stuckedEndLocationIt.GetSecond()));

      if constexpr (CONFIG::USE_REVERSE_MAPPING)
      {
        for (auto it = locationIt.GetSecond(); it != stuckedEndLocationIt.GetSecond(); ++it)
          detail::set(m_reverseMap, *it, node.first);
      }

      locationIt += nodeEntityNo;
    }

    template<bool ARE_LOCATIONS_SORTED>
    constexpr void CreateProcessingData(
      depth_t examinedLevelID,
      SI::ChildKeyGenerator const& keyGenerator,
      LocationIterator const& locationIt,
      NodeProcessingData& parentNodeProcessingData,
      NodeProcessingData& nodeProcessingData) const noexcept
    {
      auto const childChecker = typename SI::ChildCheckerFixedDepth(examinedLevelID, (*locationIt).GetFirst().GetLocationID());
      auto const childID = childChecker.GetChildID(examinedLevelID);
      auto childKey = keyGenerator.GetChildNodeKey(childID);

      parentNodeProcessingData.NodeInstance.second.LinkChild(childID, childKey);
      if constexpr (ARE_LOCATIONS_SORTED)
      {
        nodeProcessingData.EndLocationIt = std::partition_point(locationIt, parentNodeProcessingData.EndLocationIt, [&](auto const& location) {
          return childChecker.Test(location.GetFirst().GetLocationID());
        });
      }
      else
      {
        nodeProcessingData.EndLocationIt = std::partition(locationIt, parentNodeProcessingData.EndLocationIt, [&](auto const& location) {
          return childChecker.Test(location.GetFirst().GetLocationID());
        });
      }

      nodeProcessingData.NodeInstance = CreateNode(childKey);
    }

    // Build the tree in depth-first order
    template<bool ARE_LOCATIONS_SORTED, typename TResulEntityContainerView>
    constexpr void BuildSubtree(
      LocationIterator const& rootBeginLocationIt, LocationIterator const& rootEndLocationIt, NodeValueType&& rootNode, TResulEntityContainerView& nodes)
    {
      auto nodeStack = std::vector<NodeProcessingData>(Base::GetDepthNo());
      nodeStack[0] = NodeProcessingData{ std::move(rootNode), rootEndLocationIt };

      auto locationIt = rootBeginLocationIt;
      auto constexpr exitDepthID = depth_t(-1);
      for (depth_t depthID = 0; depthID != exitDepthID;)
      {
        if (!nodeStack[depthID].NodeInstance.second.IsAnyChildExist())
        {
          ProcessNode<ARE_LOCATIONS_SORTED>(depthID, locationIt, nodeStack[depthID]);
        }

        auto const isEntitesProcessed = locationIt == nodeStack[depthID].EndLocationIt;

        if (isEntitesProcessed || depthID == Base::GetMaxDepthID())
        {
          detail::emplace(nodes, std::move(nodeStack[depthID].NodeInstance));
          --depthID;
          continue;
        }

        ++depthID;
        auto const examinedLevelID = this->GetExaminationLevelID(depthID);
        auto const keyGenerator = typename SI::ChildKeyGenerator(nodeStack[depthID - 1].NodeInstance.first);
        CreateProcessingData<ARE_LOCATIONS_SORTED>(examinedLevelID, keyGenerator, locationIt, nodeStack[depthID - 1], nodeStack[depthID]);
      }
    }

  public: // Create
    // Create
    template<typename TExecMode = SeqExec, bool ARE_ENTITIES_SURELY_IN_MODELSPACE = false>
    bool Create(
      EntityContainerView entities,
      std::optional<depth_t> maxDepthIn = std::nullopt,
      std::optional<TBox> boxSpaceOptional = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {})
    {
      auto const entityNo = entities.size();
      auto const boxSpace =
        boxSpaceOptional ? detail::ConvertBox<FloatGA, GA>(*boxSpaceOptional) : (entityNo > 0 ? Base::ComputeBoundingBox(entities) : FloatGA::MakeBox());

      constexpr depth_t MAX_DEPTH_LIMIT = std::min(CONFIG::MAX_ALLOWED_DEPTH_ID, SI::MAX_THEORETICAL_DEPTH_ID);
      auto const maxDepthID =
        (!maxDepthIn || maxDepthIn == depth_t{}) ? detail::EstimateMaxDepth<GA::DIMENSION_NO, MAX_DEPTH_LIMIT>(entityNo, maxElementNoInNode) : *maxDepthIn;
      InitBase(boxSpace, maxDepthID, maxElementNoInNode, entityNo);

      if (entityNo == 0)
        return true;


      if constexpr (CONFIG::USE_REVERSE_MAPPING)
        detail::resize(m_reverseMap, entityNo);

      auto mortonIDs = std::vector<typename SI::Location>(entityNo);
      auto entityIDsSegment = m_memoryResource.AllocatePrimary(entityNo);
      auto entityIDsView = entityIDsSegment.segment;

      auto locationsZip = detail::zip_view(mortonIDs, entityIDsView);
      using Location = decltype(locationsZip)::iterator::value_type;

      ORTHOTREE_EXEC_POL_DEF(epf); // GCC 11.3
      std::transform(ORTHOTREE_EXEC_POL_ADD(epf) entities.begin(), entities.end(), locationsZip.begin(), [&](auto const& entity) -> Location {
        return { m_spaceIndexing.GetLocation(EA::GetGeometry(entity)), EA::GetEntityID(entities, entity) };
      });

      bool outOfSpace = false;
      auto endIt = locationsZip.end();
      if constexpr (!ARE_ENTITIES_SURELY_IN_MODELSPACE && !CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
      {
        endIt = std::partition(locationsZip.begin(), endIt, [](auto const& element) { return element.GetFirst().GetDepthID() != INVALID_DEPTH; });
        outOfSpace = endIt != locationsZip.end();
        if (outOfSpace)
        {
          assert(entityIDsSegment.pageID == detail::PRIMARY_PAGEID);
          auto const droppedSegment = typename detail::MemoryResource<EntityID>::MemorySegment{
            entityIDsSegment.pageID,
            std::span<EntityID>(endIt.GetSecond(), static_cast<std::size_t>(std::distance(endIt, locationsZip.end())))
          };
          m_memoryResource.Deallocate(droppedSegment);
        }
      }

      constexpr bool ARE_LOCATIONS_SORTED = std::is_same_v<TExecMode, ExecutionTags::Parallel>;
      if constexpr (ARE_LOCATIONS_SORTED)
      {
        ORTHOTREE_EXEC_POL_DEF(eps); // GCC 11.3
        std::sort(ORTHOTREE_EXEC_POL_ADD(eps) locationsZip.begin(), endIt, [](Location const& l, Location const& r) { return l.first < r.first; });
      }

      auto rootNode = *m_nodes.begin();
      m_nodes.clear();
      detail::reserve(m_nodes, detail::EstimateNodeNumber<GA::DIMENSION_NO, MAX_DEPTH_LIMIT>(entityNo, maxDepthID, maxElementNoInNode));
      BuildSubtree<ARE_LOCATIONS_SORTED>(locationsZip.begin(), endIt, std::move(rootNode), m_nodes);

      if (endIt != locationsZip.begin())
      {
        if (boxSpaceOptional && !ARE_ENTITIES_SURELY_IN_MODELSPACE)
          InitializeRootNodeBox(entities);
        else
          InitializeSubtreeMinimalNodeGeometry(GetMutableRootNodeValue(), entities);
      }

      return !outOfSpace;
    }

    // Create
    template<typename TExecMode = SeqExec, bool ARE_ENTITIES_SURELY_IN_MODELSPACE = false>
    static bool Create(
      DynamicHashOrthoTreeCore& tree,
      EntityContainerView entities,
      std::optional<depth_t> maxDepthIn = std::nullopt,
      std::optional<TBox> boxSpaceOptional = std::nullopt,
      std::size_t maxElementNoInNode = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES,
      TExecMode execMode = {})
    {
      return tree.Create<TExecMode, ARE_ENTITIES_SURELY_IN_MODELSPACE>(entities, maxDepthIn, std::move(boxSpaceOptional), maxElementNoInNode, execMode);
    }


  private:
    template<typename TOnNewLcaNode = std::monostate>
    void LinkOrphanNodes(std::vector<NodeID>&& orphanNodes, TOnNewLcaNode&& onNewLcaNode = {})
    {
      for (std::size_t i = 0; i < orphanNodes.size(); ++i)
      {
        auto const orphanNodeID = orphanNodes[i];
        auto& [parentNodeID, parentNode] = *GetParentIt(orphanNodeID);
        auto const childID = SI::GetNonDirectChildID(parentNodeID, orphanNodeID);

        if (parentNode.HasChild(childID))
        {
          auto const childNodeID = parentNode.GetChild(childID);
          auto const lcaNodeID = SI::GetLowestCommonAncestor(childNodeID, orphanNodeID);
          parentNode.LinkChild(childID, lcaNodeID);

          if (orphanNodeID == lcaNodeID)
          {
            auto orphanNodeIt = m_nodes.find(orphanNodeID);
            ORTHOTREE_CRASH_IF(orphanNodeIt == m_nodes.end(), "Orphan node does not exist!");
            auto& orphanNode = orphanNodeIt->second;
            auto const childIDOfOrphanNode = SI::GetNonDirectChildID(orphanNodeID, childNodeID);
            if (orphanNode.HasChild(childIDOfOrphanNode))
              orphanNodes.push_back(orphanNode.GetChild(childIDOfOrphanNode));

            orphanNode.LinkChild(childIDOfOrphanNode, childNodeID);
          }
          else
          {
            auto [lcaIt, _] = m_nodes.try_emplace(lcaNodeID);
            InitNodeGeometry(&*lcaIt);
            auto& lcaNode = lcaIt->second;
            lcaNode.LinkChild(SI::GetNonDirectChildID(lcaNodeID, childNodeID), childNodeID);
            lcaNode.LinkChild(SI::GetNonDirectChildID(lcaNodeID, orphanNodeID), orphanNodeID);
          }

          if constexpr (!std::is_same_v<std::remove_cvref_t<TOnNewLcaNode>, std::monostate>)
            onNewLcaNode(lcaNodeID);
        }
        else
        {
          parentNode.LinkChild(childID, orphanNodeID);
        }
      }
    }

    struct BulkEntityLocation
    {
      typename SI::Location location;
      EntityID id;
    };

    template<bool ROUTE_INTO_EXISTING_TREE, typename TOnNodeTouched, typename TOnNewLcaNode = std::monostate>
    void InsertEntityLocations(
      std::span<BulkEntityLocation> buffer, TOnNodeTouched&& onNodeTouched, TOnNewLcaNode&& onNewLcaNode = {})
    {
      using IndexT = storage_index_t;
      constexpr bool IS_ELEMENT_DEPTH_SPECIFIC = (EA::GEOMETRY_TYPE != GeometryType::Point);
      constexpr dim_t DIMENSION_NO = GA::DIMENSION_NO;
      // Performance note: keep kSortThreshold >= 1024; lowering it (e.g. to 256) triggers radix partitioning on
      // N ~= 1,000 batches where a single cache-local std::sort is >2x faster.
      constexpr IndexT kSortThreshold = 1024;

      using Location = typename SI::Location;
      using LowestCommonAncestorCalculator = typename SI::template LowestCommonAncestorCalculator<IS_ELEMENT_DEPTH_SPECIFIC>;

      struct WorkItem
      {
        IndexT begin;
        IndexT end;
        uint32_t bitsRemaining;
        Location location;
      };

      auto const entryCount = static_cast<IndexT>(buffer.size());
      if (entryCount == 0)
        return;

      auto const maxDepthID = Base::GetMaxDepthID();
      auto const maxElementNo = Base::GetMaxElementNum();

      // Configurable digit width.
      // Performance note: considering 32 KiB L1D (512 cache lines) and 64-entry L1 DTLB, 3D must stay at 6 bits
      // (64 buckets). Using 9 bits (512 buckets) may look faster around N = 10k (fits in L2) but causes severe
      // L1/TLB thrashing at N = 1M (~3x regression on Point Insert__Bulk).
      constexpr uint32_t kRadixBits = DIMENSION_NO > 16 ? 6u : (DIMENSION_NO > 8 ? 8u : (8 / DIMENSION_NO) * DIMENSION_NO);
      constexpr uint32_t kRadixMaxSize = 1u << kRadixBits;

      auto const totalBits = static_cast<uint32_t>(maxDepthID * DIMENSION_NO);

      // In-place partition of buffer[begin..end) using bits [shift, shift+numBits).
      auto bucketSort = [&](auto& activeBuckets, auto& histogram, auto& offsets, auto& data, auto const& GetBucketID) {
        auto leaderBucketIt = activeBuckets.begin();
        uint32_t leaderBucketID = 0;
        IndexT leaderBucketEndIdx = 0;
        IndexT fromIdx = 0;
        for (;;)
        {
          if (fromIdx == leaderBucketEndIdx)
          {
            leaderBucketID = *leaderBucketIt;
            ++leaderBucketIt;
            if (leaderBucketIt == activeBuckets.end())
              break;

            if (histogram[leaderBucketID] == 0)
              continue;

            fromIdx = offsets[leaderBucketID];
            leaderBucketEndIdx = fromIdx + histogram[leaderBucketID];
            histogram[leaderBucketID] = 0;
          }

          auto bucketID = GetBucketID(data[fromIdx].location.GetLocationID());
          if (leaderBucketID == bucketID)
          {
            ++fromIdx;
          }
          else
          {
            std::swap(data[fromIdx], data[offsets[bucketID]]);

            ++offsets[bucketID];
            --histogram[bucketID];
          }
        }
      };

      // Computes per-bucket LCA fold during histogram pass (zero extra scan).
      auto const radixPartition = [&](IndexT begin, IndexT end, uint32_t bitsToTest, auto& workStack) {
        uint32_t const numBits = std::min(kRadixBits, bitsToTest);
        uint32_t const radixShift = bitsToTest - numBits;
        uint32_t const radixMask = (1u << numBits) - 1;

        auto const GetBucketID = [radixShift, radixMask](SI::LocationIDCR key) noexcept -> uint32_t {
          if constexpr (SI::IS_LINEAR_TREE)
            return static_cast<uint32_t>(key >> radixShift) & radixMask;
          else
            return static_cast<uint32_t>(((key >> radixShift) & typename SI::LocationID(radixMask)).to_ulong());
        };

        // Histogram + active bucket tracking + per-bucket LCA fold
        auto histogram = std::array<IndexT, kRadixMaxSize>{};
        auto activeBuckets = Partitioning::flagset<kRadixMaxSize>{};
        auto bucketFolds = std::array<LowestCommonAncestorCalculator, kRadixMaxSize>{};

        for (IndexT i = begin; i < end; ++i)
        {
          auto const& loc = buffer[i].location;
          auto const b = GetBucketID(loc.GetLocationID());
          if (histogram[b] == 0)
            bucketFolds[b] = LowestCommonAncestorCalculator(loc);
          else
            bucketFolds[b].Add(loc);

          ++histogram[b];
          activeBuckets.set(b);
        }

        // Prefix sum (only active buckets)
        auto offsets = std::array<IndexT, kRadixMaxSize>{};
        IndexT sum = begin;
        for (auto b : activeBuckets)
        {
          offsets[b] = sum;
          sum += histogram[b];

          auto location = bucketFolds[b].GetLocation(Base::GetMaxDepthID());

          auto const levelID = Base::GetMaxDepthID() - location.GetDepthID();
          workStack.push_back({ offsets[b], sum, std::min(levelID * DIMENSION_NO, radixShift), location });
        }

        if (activeBuckets.size() == 1)
          return;

        bucketSort(activeBuckets, histogram, offsets, buffer, GetBucketID);
      };

      auto orphanNodes = std::vector<NodeID>{};

      auto const placeSingleEntity = [&](BulkEntityLocation const& entity) {
        auto const targetNodeID = m_spaceIndexing.GetNodeID(entity.location);
        auto nodeIt = GetNodeIt(m_nodes, targetNodeID);
        assert(nodeIt != m_nodes.end());

        NodeID destNodeID = nodeIt->first;
        if (destNodeID != targetNodeID && nodeIt->second.IsAnyChildExist())
        {
          auto const childID = SI::GetNonDirectChildID(destNodeID, targetNodeID);
          if (nodeIt->second.HasChild(childID))
          {
            auto const existingChildNodeID = nodeIt->second.GetChild(childID);
            auto const lcaNodeID = SI::GetLowestCommonAncestor(existingChildNodeID, targetNodeID);
            destNodeID = (lcaNodeID == targetNodeID) ? targetNodeID : SI::GetDirectChildNodeID(lcaNodeID, targetNodeID);
          }
          else
          {
            destNodeID = SI::GetDirectChildNodeID(destNodeID, targetNodeID);
          }

          auto [destIt, isInserted] = m_nodes.try_emplace(destNodeID);
          if (isInserted)
          {
            orphanNodes.push_back(destNodeID);
            InitNodeGeometry(&*destIt);
          }
          nodeIt = destIt;
        }

        auto const existingElementNum = nodeIt->second.GetEntitiesSize();
        onNodeTouched(entity.location, nodeIt->first, existingElementNum);
        AddNodeEntity(&*nodeIt, entity.id);
      };

      // Emit range as a single node using precomputed LCA fold. Zero scan.
      auto const emitCluster = [&](IndexT begin, IndexT end, Location const& location) {
        auto const elementNum = static_cast<std::size_t>(end - begin);
        if (elementNum == 0)
          return;

        if constexpr (ROUTE_INTO_EXISTING_TREE)
        {
          if (elementNum <= maxElementNo)
          {
            auto const clusterNodeID = m_spaceIndexing.GetNodeID(location);
            if (auto existingIt = m_nodes.find(clusterNodeID); existingIt != m_nodes.end())
            {
              if (existingIt->second.IsAnyChildExist())
              {
                for (IndexT i = begin; i < end; ++i)
                  placeSingleEntity(buffer[i]);
                return;
              }
            }
            else if (clusterNodeID != GetRootNodeID())
            {
              auto const parentIt = GetParentIt(clusterNodeID);
              if (parentIt != m_nodes.end())
              {
                if (parentIt->second.IsAnyChildExist())
                {
                  auto const childID = SI::GetNonDirectChildID(parentIt->first, clusterNodeID);
                  if (parentIt->second.HasChild(childID))
                  {
                    for (IndexT i = begin; i < end; ++i)
                      placeSingleEntity(buffer[i]);
                    return;
                  }
                }
                else if (parentIt->second.GetEntitiesSize() + elementNum <= maxElementNo)
                {
                  auto& entitySegment = parentIt->second.GetEntitySegment();
                  auto const existingElementNum = entitySegment.segment.size();
                  onNodeTouched(location, parentIt->first, existingElementNum);
                  m_memoryResource.IncreaseSegment(entitySegment, elementNum);

                  for (std::size_t i = 0; i < elementNum; ++i)
                    entitySegment.segment[existingElementNum + i] = buffer[begin + i].id;

                  if constexpr (CONFIG::USE_REVERSE_MAPPING)
                  {
                    for (std::size_t i = 0; i < elementNum; ++i)
                      UpdateReverseMap(buffer[begin + i].id, parentIt->first);
                  }
                  return;
                }
              }
            }
          }
        }

        auto nodeID = m_spaceIndexing.GetNodeID(location);
        auto [it, isInserted] = m_nodes.try_emplace(nodeID);
        auto& entitySegment = it->second.GetEntitySegment();
        auto existingElementNum = entitySegment.segment.size();
        onNodeTouched(location, nodeID, existingElementNum);

        if (isInserted)
        {
          orphanNodes.push_back(nodeID);
          InitNodeGeometry(&*it);
          entitySegment = m_memoryResource.Allocate(elementNum);
        }
        else
          m_memoryResource.IncreaseSegment(entitySegment, elementNum);

        for (std::size_t i = 0; i < elementNum; ++i)
          entitySegment.segment[existingElementNum + i] = buffer[begin + i].id;

        // Update reverse map
        if constexpr (CONFIG::USE_REVERSE_MAPPING)
        {
          for (std::size_t i = 0; i < elementNum; ++i)
            UpdateReverseMap(buffer[begin + i].id, nodeID);
        }
      };

      // Linear walk over pre-sorted buffer[begin..end), emits tree nodes.
      auto const emitSortedRange = [&](IndexT begin, IndexT end) {
        IndexT clusterBegin = begin;
        while (clusterBegin < end)
        {
          auto lcah = LowestCommonAncestorCalculator(buffer[clusterBegin].location);

          IndexT clusterEnd = clusterBegin + 1;
          while (clusterEnd < end)
          {
            auto newLcah = lcah;
            newLcah.Add(buffer[clusterEnd].location);

            auto const newDepthID = newLcah.GetLocation(maxDepthID).GetDepthID();
            auto const clusterSize = static_cast<std::size_t>(clusterEnd - clusterBegin + 1);

            if (clusterSize > maxElementNo && newDepthID < maxDepthID)
            {
              auto const curDepthID = lcah.GetLocation(maxDepthID).GetDepthID();
              if (newDepthID < curDepthID)
                break;
            }

            lcah = newLcah;
            ++clusterEnd;
          }
          auto const clusterLocation = lcah.GetLocation(maxDepthID);

          if constexpr (IS_ELEMENT_DEPTH_SPECIFIC)
          {
            auto const clusterDepthID = clusterLocation.GetDepthID();
            auto const clusterSize = static_cast<std::size_t>(clusterEnd - clusterBegin);

            if (clusterSize > maxElementNo && clusterDepthID < maxDepthID)
            {
              IndexT stuckEnd = clusterBegin;
              while (stuckEnd < clusterEnd && buffer[stuckEnd].location.GetDepthID() <= clusterDepthID)
              {
                ++stuckEnd;
              }

              if (stuckEnd < clusterEnd)
              {
                if (stuckEnd > clusterBegin)
                {
                  emitCluster(clusterBegin, stuckEnd, clusterLocation);
                  clusterBegin = stuckEnd;
                  continue;
                }
              }
            }
          }

          emitCluster(clusterBegin, clusterEnd, clusterLocation);
          clusterBegin = clusterEnd;
        }
      };

      if constexpr (ROUTE_INTO_EXISTING_TREE)
      {
        if (entryCount <= maxElementNo)
        {
          auto lcah = LowestCommonAncestorCalculator(buffer[0].location);
          for (IndexT i = 1; i < entryCount; ++i)
            lcah.Add(buffer[i].location);

          emitCluster(0, entryCount, lcah.GetLocation(maxDepthID));
          LinkOrphanNodes(std::move(orphanNodes), std::forward<TOnNewLcaNode>(onNewLcaNode));
          return;
        }
      }

      auto workStack = std::vector<WorkItem>{};
      workStack.reserve(64);
      workStack.push_back({ 0, entryCount, totalBits, SI::GetRootLocation() });

      while (!workStack.empty())
      {
        auto const w = workStack.back();
        workStack.pop_back();

        auto const elementNum = w.end - w.begin;
        if (elementNum == 0)
          continue;

        // Terminal: fits in one node -> emit directly using precomputed fold (zero scan)
        if (elementNum <= maxElementNo)
        {
          emitCluster(w.begin, w.end, w.location);
          continue;
        }

        // Size-based strategy: sort+walk if fits cache, else radix partition.
        // If bitsRemaining == 0, we can't partition further, so we MUST sort and walk.
        if (elementNum <= kSortThreshold || w.bitsRemaining == 0)
        {
          std::sort(buffer.begin() + w.begin, buffer.begin() + w.end, [](BulkEntityLocation const& a, BulkEntityLocation const& b) {
            return Location::template IsLess<IS_ELEMENT_DEPTH_SPECIFIC>(a.location, b.location);
          });
          emitSortedRange(w.begin, w.end);
        }
        else
        {
          radixPartition(w.begin, w.end, w.bitsRemaining, workStack);
        }
      }

      LinkOrphanNodes(std::move(orphanNodes), std::forward<TOnNewLcaNode>(onNewLcaNode));
    }

    template<typename TNewEntities, typename TExecMode = SeqExec>
    constexpr void UpdateNodeGeometry(
      [[maybe_unused]] std::vector<std::pair<typename SI::Location, std::size_t>> changedNodes,
      [[maybe_unused]] TNewEntities const& newEntities,
      [[maybe_unused]] std::size_t existingEntityNum,
      [[maybe_unused]] TExecMode execMode = {})
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        if (changedNodes.empty())
          return;

        std::sort(changedNodes.begin(), changedNodes.end(), [](auto const& lhs, auto const& rhs) {
          return SI::Location::template IsLess<true>(lhs.first, rhs.first);
        });
        auto const& changedNodesInDFS = changedNodes;

        // Performance note: when newEntities is already a contiguous range of EntityGeometry, index it directly
        // to avoid allocating and copying an entire temporary vector (up to tens of MB on large MBR bulk inserts).
        constexpr bool IS_CONTIGUOUS_GEOMETRY_RANGE =
          (EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed) &&
          std::is_convertible_v<std::ranges::range_value_t<decltype(newEntities)>, typename EA::Geometry>;
        constexpr bool IS_DIRECT_GEOMETRY_RANGE =
          IS_CONTIGUOUS_GEOMETRY_RANGE &&
          std::ranges::contiguous_range<decltype(newEntities)> &&
          std::is_same_v<std::remove_cvref_t<std::ranges::range_value_t<decltype(newEntities)>>, EntityGeometry>;

        auto entityGeometries = std::conditional_t<
          IS_DIRECT_GEOMETRY_RANGE,
          std::monostate,
          std::conditional_t<IS_CONTIGUOUS_GEOMETRY_RANGE, std::vector<EntityGeometry>, std::unordered_map<EntityID, EntityGeometry>>>{};

        if constexpr (!IS_DIRECT_GEOMETRY_RANGE)
        {
          detail::reserve(entityGeometries, detail::size(newEntities));

          ORTHOTREE_EXEC_POL_DEF(epu);
          if constexpr (IS_CONTIGUOUS_GEOMETRY_RANGE)
          {
            entityGeometries.resize(detail::size(newEntities));
            std::for_each(ORTHOTREE_EXEC_POL_ADD(epu) newEntities.begin(), newEntities.end(), [&](auto const& item) {
              entityGeometries[detail::getKeyPart(newEntities, item)] = item;
            });
          }
          else
          {
            std::for_each(newEntities.begin(), newEntities.end(), [&](auto const& item) {
              using T = std::remove_cvref_t<decltype(item)>;
              if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed && std::is_convertible_v<T, typename EA::Entity>)
              {
                entityGeometries.try_emplace(EA::GetEntityID(item), EA::GetGeometry(item));
              }
              else if constexpr (requires(T v) {
                                   []<typename U>(U&& u) {
                                     auto [a, b] = u;
                                   }(v);
                                 })
              {
                auto const& [entityID, entityGeometry] = item;
                entityGeometries.try_emplace(static_cast<EntityID>(entityID), entityGeometry);
              }
              else
              {
                static_assert(false, "EntityID cannot be determined for non-keyed entities in a non-contiguous container.");
              }
            });
          }
        }

        auto getNewEntityGeometry = [&](EntityID id) -> EntityGeometry const& {
          if constexpr (IS_DIRECT_GEOMETRY_RANGE)
            return std::ranges::data(newEntities)[id - existingEntityNum];
          else if constexpr (IS_CONTIGUOUS_GEOMETRY_RANGE)
            return entityGeometries[id - existingEntityNum];
          else
            return entityGeometries.at(id);
        };

        // Reverse DFS order
        int changedNodesInDFSIndex = int(changedNodesInDFS.size() - 1);
        for (int i = changedNodesInDFSIndex; i >= 0; --i)
        {
          auto const& [location, beginID] = changedNodesInDFS[i];
          auto const nodeID = m_spaceIndexing.GetNodeID(location);
          auto lcaNodeID = i == 0 ? GetRootNodeID() : SI::GetLowestCommonAncestor(changedNodesInDFS[i - 1].first, location, Base::GetMaxDepthID());

          auto nodeIt = m_nodes.find(nodeID);

          auto const& entityIDs = GetNodeEntities(&*nodeIt);
          auto& nodeGeometry = nodeIt->second.GetGeometry();
          bool const isInitialized = IsNodeGeometryInitialized(nodeGeometry);

          bool nodeChanged = false;
          NodeBox nodeBox = FloatGA::MakeBox();
          if (isInitialized)
          {
            auto const& [minPoint, size] = nodeGeometry;
            nodeBox = FloatGA::MakeBox(minPoint, FloatGA::Add(minPoint, size));
          }
          else
          {
            nodeBox = FloatGA::MakeBoxInverted();
            nodeChanged = true;
          }

          auto const nodeBoxOriginal = nodeBox;
          for (auto it = std::next(entityIDs.begin(), beginID); it != entityIDs.end(); ++it)
            detail::UniteInBox<FloatGA, GA>(nodeBox, getNewEntityGeometry(*it));

          // it is possible that it is a new Parent node (LCA), it should update by all children
          for (auto const& childNodeID : GetNodeChildren(&*nodeIt))
            FloatGA::UniteBoxes(nodeBox, GetNodeBox(GetNodeValue(childNodeID)));

          nodeChanged = nodeChanged || !FloatGA::AreBoxesEqualExact(nodeBoxOriginal, nodeBox);
          if (nodeChanged)
            nodeIt->second.GetGeometry() = { FloatGA::GetBoxMinPoint(nodeBox), FloatGA::GetBoxSize(nodeBox) };

          NodeID workingNodeID = nodeID;
          NodeBox workingBox = nodeBox;
          while (nodeChanged && workingNodeID != GetRootNodeID())
          {
            auto parentNodeIt = GetParentIt(m_nodes, workingNodeID);
            auto const parentNodeID = parentNodeIt->first;
            auto parentNodeBox = GetNodeBox(&*parentNodeIt);
            auto const parentNodeBoxOriginal = parentNodeBox;

            FloatGA::UniteBoxes(parentNodeBox, workingBox);
            nodeChanged = !FloatGA::AreBoxesEqualExact(parentNodeBoxOriginal, parentNodeBox);

            if (nodeChanged)
              parentNodeIt->second.GetGeometry() = { FloatGA::GetBoxMinPoint(parentNodeBox), FloatGA::GetBoxSize(parentNodeBox) };

            if (parentNodeID == lcaNodeID || SI::GetDepthID(parentNodeID) < SI::GetDepthID(lcaNodeID))
              break;

            workingNodeID = parentNodeID;
            workingBox = parentNodeBox;
          }
        }
      }
    }

  public:
    // Insert entities into the octree. Returns true if all entities were inserted successfully, false otherwise.
    // Input: Accepted newEntities containers: std::span<EA::Geometry>, TContainer<[EA::EntityID, EA::Geometry]>, TContainer<EA:Entity>
    // Output: failedEntities contains the IDs of entities that were not inserted if there were any. (Only if CONFIG::ALLOW_OUT_OF_SPACE_INSERTION == false)
    template<typename TExecMode = SeqExec>
    bool Insert(auto&& newEntities, EA::EntityContainerView existingEntities, TExecMode execMode = {}, std::unordered_set<EntityID, typename EA::Hash>* failedEntities = nullptr)
      requires std::ranges::input_range<decltype(newEntities)> &&
               (std::convertible_to<std::ranges::range_value_t<decltype(newEntities)>, typename EA::Geometry> ||
                std::convertible_to<std::ranges::range_value_t<decltype(newEntities)>, typename EA::Entity> ||
                requires(std::ranges::range_value_t<decltype(newEntities)> v) { v.first; v.second; } ||
                requires(std::ranges::range_value_t<decltype(newEntities)> v) {
                  // Structured binding check that is less likely to trigger hard errors on arrays
                  []<typename U>(U&& u) { [[maybe_unused]]auto [a, b] = u; }(v);
                })
    {
      using Location = typename SI::Location;

      auto newEntityCount = newEntities.size();
      if (newEntityCount == 0)
        return true;

      auto const existingEntityNum = EA::GetEntityCount(existingEntities);

      // Morton code creation
      auto buffer = std::vector<BulkEntityLocation>(newEntityCount);
      ORTHOTREE_EXEC_POL_DEF(ept); // GCC 11.3
      std::transform(ORTHOTREE_EXEC_POL_ADD(ept) newEntities.begin(), newEntities.end(), buffer.begin(), [&](auto const& item) -> BulkEntityLocation {
        using T = std::remove_cvref_t<decltype(item)>;
        if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed && std::is_convertible_v<T, typename EA::Entity>)
        {
          return { m_spaceIndexing.GetLocation(EA::GetGeometry(item)), EA::GetEntityID(item) };
        }
        else if constexpr (std::is_convertible_v<T, typename EA::Geometry> && std::ranges::contiguous_range<decltype(newEntities)>)
        {
          auto const entityID = static_cast<EntityID>(existingEntityNum + detail::getID(newEntities, item));
          return { m_spaceIndexing.GetLocation(item), entityID };
        }
        else if constexpr (requires(T v) {
                             []<typename U>(U&& u) {
                               auto [a, b] = u;
                             }(v);
                           })
        {
          auto const& [entityID, entityGeometry] = item;
          return { m_spaceIndexing.GetLocation(entityGeometry), static_cast<EntityID>(entityID) };
        }
        else
        {
          static_assert(false, "EntityID cannot be determined for non-keyed entities in a non-contiguous container.");
        }
      });

      // Check if all entities are within the tree bounds
      bool isAllEntitiesInserted = true;
      if constexpr (!CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
      {
        auto const endIt =
          std::partition(buffer.begin(), buffer.end(), [](auto const& element) { return element.location.GetDepthID() != INVALID_DEPTH; });
        newEntityCount = std::distance(buffer.begin(), endIt);
        isAllEntitiesInserted = endIt == buffer.end();

        if (!isAllEntitiesInserted && failedEntities)
        {
          failedEntities->reserve(failedEntities->size() + static_cast<std::size_t>(std::distance(endIt, buffer.end())));
          for (auto it = endIt; it != buffer.end(); ++it)
            failedEntities->insert(it->id);
        }

        if constexpr (EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed)
        {
          if (!isAllEntitiesInserted)
            return false;
        }
      }

      if constexpr (CONFIG::USE_REVERSE_MAPPING)
        detail::resize(m_reverseMap, existingEntityNum + newEntityCount);

      auto changedNodes = std::vector<std::pair<Location, std::size_t>>{};
      InsertEntityLocations<false>(
        std::span<BulkEntityLocation>(buffer.data(), newEntityCount),
        [&](Location const& location, NodeIDCR, std::size_t existingElementNum) { changedNodes.emplace_back(location, existingElementNum); });

      UpdateNodeGeometry(std::move(changedNodes), newEntities, existingEntityNum, execMode);

      return isAllEntitiesInserted;
    }


  private:
    auto AddNode(NodeIDCR nodeID)
    {
      auto [nodeIt, isNew] = m_nodes.try_emplace(nodeID);
      assert(isNew);

      InitNodeGeometry(&*nodeIt);

      auto& [parentNodeID, parentNode] = *GetParentIt(nodeID);
      auto const childID = SI::GetNonDirectChildID(parentNodeID, nodeID);

      if (!parentNode.HasChild(childID))
      {
        parentNode.LinkChild(childID, nodeID);
        // leaf node does not have MBR geometry yet
        return nodeIt;
      }

      auto const childNodeID = parentNode.GetChild(childID);
      auto const lcaNodeID = SI::GetLowestCommonAncestor(childNodeID, nodeID);
      parentNode.LinkChild(childID, lcaNodeID);

      if (nodeID == lcaNodeID)
      {
        nodeIt->second.LinkChild(SI::GetNonDirectChildID(lcaNodeID, childNodeID), childNodeID);
        return nodeIt;
      }
      else
      {
        auto [lcaIt, _] = m_nodes.emplace(lcaNodeID, Node{});
        InitNodeGeometry(&*lcaIt);

        auto& lcaNode = lcaIt->second;
        lcaNode.LinkChild(SI::GetNonDirectChildID(lcaNodeID, childNodeID), childNodeID);
        lcaNode.LinkChild(SI::GetNonDirectChildID(lcaNodeID, nodeID), nodeID);

        if constexpr (detail::is_reference_stable_v<decltype(m_nodes)>)
          return nodeIt;
        else
          return m_nodes.find(nodeID);
      }
    }

    static auto GetParentIt(auto& nodes, NodeID nodeID) noexcept
    {
      auto endIt = nodes.end();
      for (nodeID = SI::GetParentKey(nodeID); SI::IsValidKey(nodeID); nodeID = SI::GetParentKey(nodeID))
      {
        auto nodeIt = nodes.find(nodeID);
        if (nodeIt != endIt)
          return nodeIt;
      }

      return endIt;
    }

    static auto GetNodeIt(auto& nodes, auto const& searchNodeID) noexcept
    {
      auto const endIt = nodes.end();
      if (!SI::IsValidKey(searchNodeID))
        return endIt;

      auto const nodeIt = nodes.find(searchNodeID);
      if (nodeIt == endIt)
        return GetParentIt(nodes, searchNodeID);

      return nodeIt;
    }

    auto GetParentIt(NodeID nodeID) const noexcept { return GetParentIt(m_nodes, nodeID); }
    auto GetParentIt(NodeID nodeID) noexcept { return GetParentIt(m_nodes, nodeID); }
    auto GetNodeIt(auto const& searchGeometry) const noexcept { return GetNodeIt(m_nodes, m_spaceIndexing.GetNodeID(searchGeometry)); }
    auto GetNodeIt(auto const& searchGeometry) noexcept { return GetNodeIt(m_nodes, m_spaceIndexing.GetNodeID(searchGeometry)); }

    constexpr void UpdateReverseMap(EntityID entityID, NodeIDCR nodeID)
    {
      if constexpr (CONFIG::USE_REVERSE_MAPPING)
      {
        if constexpr (EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed)
        {
          auto size = detail::size(m_reverseMap);
          if (entityID >= size)
            detail::resize(m_reverseMap, std::size_t(entityID + 1));
        }

        detail::set(m_reverseMap, entityID, nodeID);
      }
    }

    NodeBox InitializeSubtreeMinimalNodeGeometry(MutableNodeValue nodeValue, EntityContainerView entities) noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        auto nodeBox = FloatGA::MakeBoxInverted();

        // Union with all children
        for (auto const& childNodeID : GetNodeChildren(nodeValue))
        {
          auto childNodeValue = GetMutableNodeValue(childNodeID);
          auto childNodeBox = InitializeSubtreeMinimalNodeGeometry(childNodeValue, entities);
          FloatGA::UniteBoxes(nodeBox, childNodeBox);
        }

        // Union with all entities
        for (auto const& entityID : GetNodeEntities(nodeValue))
          detail::UniteInBox<FloatGA, GA>(nodeBox, EA::GetGeometry(entities, entityID));

        nodeValue->second.GetGeometry() = { FloatGA::GetBoxMinPoint(nodeBox), FloatGA::GetBoxSize(nodeBox) };
        return nodeBox;
      }
      else
      {
        return {};
      }
    }

    // Cascade update of node geometry by a new geometry
    template<bool IS_ROOT_UPDATE = false>
    void UpdateMinimalNodeGeometry(MutableNodeValue nodeValue, NodeBox const& newGeometryBox) noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        auto& nodeGeometry = nodeValue->second.GetGeometry();
        bool const isInitialized = IsNodeGeometryInitialized(nodeGeometry);
        bool isChanged = false;
        auto& [minPoint, size] = nodeGeometry;
        if (!isInitialized)
        {
          isChanged = true;

          auto nodeBox = FloatGA::MakeBoxInverted();
          FloatGA::UniteBoxes(nodeBox, newGeometryBox);

          // it is possible that it is a new Parent node (LCA), it should update by all children
          for (auto const& childNodeID : GetNodeChildren(nodeValue))
            FloatGA::UniteBoxes(nodeBox, GetNodeBox(GetNodeValue(childNodeID)));

          minPoint = FloatGA::GetBoxMinPoint(nodeBox);
          size = FloatGA::GetBoxSize(nodeBox);
        }
        else
        {
          for (dim_t d = 0; d < GA::DIMENSION_NO; ++d)
          {
            auto minVal = FloatGA::GetPointC(minPoint, d);
            auto maxVal = minVal + FloatGA::GetPointC(size, d);

            auto const newMinVal = FloatGA::GetBoxMinC(newGeometryBox, d);
            if (newMinVal < minVal)
            {
              minVal = newMinVal;
              FloatGA::SetPointC(minPoint, d, minVal);
              isChanged = true;
            }

            auto const newMaxVal = FloatGA::GetBoxMaxC(newGeometryBox, d);
            if (newMaxVal > maxVal)
            {
              maxVal = newMaxVal;
              isChanged = true;
            }

            FloatGA::SetPointC(size, d, maxVal - minVal);
          }
        }

        if (isChanged)
        {
          auto parentNodeIt = GetParentIt(nodeValue->first);
          if (parentNodeIt != m_nodes.end())
            UpdateMinimalNodeGeometry(&*parentNodeIt, newGeometryBox);
        }
      }
      else if constexpr (IS_ROOT_UPDATE && (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint || CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None))
      {
        assert(nodeValue == GetMutableRootNodeValue());
        auto nodeBox = GetNodeBox(nodeValue);
        FloatGA::UniteBoxes(nodeBox, newGeometryBox);

        Base::SetTreeSize(FloatGA::GetBoxSize(nodeBox));
        auto const nodeMin = FloatGA::GetBoxMinPoint(nodeBox);
        if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
          nodeValue->second.GetGeometry() = nodeMin;
        else
          Base::SetRealTreeMinPoint(nodeMin);
      }
    }

    // Cascade initialization of node geometry
    void InitializeMinimalNodeGeometry(MutableNodeValue nodeValue, bool isCascadeMode = false, std::optional<NodeBox> entityBox = std::nullopt) noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        auto nodeBox = FloatGA::MakeBoxInverted();
        if (entityBox)
          FloatGA::UniteBoxes(nodeBox, *entityBox);

        // Union with all children
        auto const& children = GetNodeChildren(nodeValue);
        for (auto const& childNodeID : children)
        {
          auto const childNodeValue = GetNodeValue(childNodeID);
          if (!IsNodeGeometryInitialized(childNodeValue->second.GetGeometry()))
          {
            assert(false);
            continue;
          }

          const auto childBox = GetNodeBox(childNodeValue);
          FloatGA::UniteBoxes(nodeBox, childBox);
        }

        // Initialize geometry
        nodeValue->second.GetGeometry() = { FloatGA::GetBoxMinPoint(nodeBox), FloatGA::GetBoxSize(nodeBox) };

        if (isCascadeMode)
        {
          auto parentNodeIt = GetParentIt(nodeValue->first);
          if (parentNodeIt != m_nodes.end())
          {
            UpdateMinimalNodeGeometry(&*parentNodeIt, nodeBox);
          }
        }
      }
    }

    // Cascade initialization of node geometry
    void InitializeMinimalNodeGeometry(MutableNodeValue nodeValue, EntityContainerView entities, bool isCascadeMode = false) noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        auto nodeBox = FloatGA::MakeBoxInverted();

        // Union with all entities
        auto const& entityIDs = GetNodeEntities(nodeValue);
        for (auto const& entityID : entityIDs)
          detail::UniteInBox<FloatGA, GA>(nodeBox, EA::GetGeometry(entities, entityID));

        InitializeMinimalNodeGeometry(nodeValue, isCascadeMode, nodeBox);
      }
    }

    void InitializeRootNodeBox(EntityContainerView entities) noexcept
    {
      auto rootNodeValue = GetMutableRootNodeValue();
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        InitializeSubtreeMinimalNodeGeometry(rootNodeValue, entities);
      }
      else if constexpr (CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
      {
        auto nodeBox = GetNodeBox(rootNodeValue);
        if (!IsNodeGeometryInitialized(rootNodeValue->second.GetGeometry()))
          nodeBox = FloatGA::MakeBoxInverted();

        auto const& entityIDs = GetNodeEntities(rootNodeValue);
        for (auto const& entityID : entityIDs)
          detail::UniteInBox<FloatGA, GA>(nodeBox, EA::GetGeometry(entities, entityID));

        if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
        {
          Base::SetRealTreeMinPoint(FloatGA::GetBoxMinPoint(nodeBox));
          Base::SetTreeSize(FloatGA::GetBoxSize(nodeBox));
        }
        else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
        {
          rootNodeValue->second.GetGeometry() = FloatGA::GetBoxMinPoint(nodeBox);
          Base::SetTreeSize(FloatGA::GetBoxSize(nodeBox));
        }
      }
    }

#ifdef ORTHOTREE__PUBLIC_NODE_INTERFACE
  public:
#else
  private:
#endif // ORTHOTREE__PUBLIC_NODE_INTERFACE

    constexpr NodeID Find(EntityID entityID) const noexcept
    {
      if constexpr (CONFIG::USE_REVERSE_MAPPING)
      {
        auto const pNodeID = detail::get_if(m_reverseMap, entityID);
        if (!pNodeID)
          return GetNoneNodeID();

        return *pNodeID;
      }
      else
      {
        auto const it = std::find_if(m_nodes.begin(), m_nodes.end(), [&](auto const& keyAndValue) {
          auto const& entities = GetNodeEntities(&keyAndValue);
          return std::ranges::find(entities, entityID) != entities.end();
        });
        return it == m_nodes.end() ? GetNoneNodeID() : it->first;
      }
    }

    bool IsEveryEntityUnique() const
    {
#ifdef ORTHOTREE__DEBUG_CHECKS
      auto ids = std::vector<EntityID>();
      ids.reserve(100);
      std::for_each(m_nodes.begin(), m_nodes.end(), [&](auto& nodeValue) {
        auto const& entities = GetNodeEntities(&nodeValue);
        ids.insert(ids.end(), entities.begin(), entities.end());
      });

      auto const idsSizeBeforeUnique = ids.size();
      detail::sortAndUnique(ids);
      return idsSizeBeforeUnique == ids.size();
#else
      return true;
#endif
    }

  private:
    bool IsGeometryInTree(EA::Geometry const& entityGeometry, TFloatScalar tolerance) const noexcept
    {
      const auto treeBox = GetBox();
      if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
      {
        return GA::DoesBoxContainPoint(treeBox, entityGeometry, tolerance);
      }
      else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
      {
        return GA::AreBoxesOverlapped(treeBox, entityGeometry, true, false, tolerance);
      }
      else
      {
        static_assert(false, "Unsupported geometry type!");
      }
    }

    enum class OutOfSpaceInsertionResult
    {
      NotHandled,
      InsertedIntoRoot,
      Denied
    };
    OutOfSpaceInsertionResult HandleOutOfSpaceInsertion(EntityID entityID, EA::Geometry const& entityGeometry)
    {
      if (!IsGeometryInTree(entityGeometry, GA::BASE_TOLERANCE))
      {
        if constexpr (CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
        {
          auto nodeValue = GetMutableNodeValue(GetRootNodeID());
          AddNodeEntity(nodeValue, entityID);
          UpdateMinimalNodeGeometry<true>(nodeValue, detail::ConvertEntityToBox<FloatGA, GA>(entityGeometry));
          return OutOfSpaceInsertionResult::InsertedIntoRoot;
        }
        else
        {
          return OutOfSpaceInsertionResult::Denied;
        }
      }

      return OutOfSpaceInsertionResult::NotHandled;
    }

  public:
    // Insert entity into the tree. If allowLeafCreation is true: The smallest node will be chosen by the max depth. If allowLeafCreation is false: The smallest existing level on the branch will be chosen.
    bool InsertIntoLeaf(EntityID entityID, EA::Geometry const& entityGeometry, InsertionMode insertionMode = InsertionMode::ExistingLeaf)
    {
      assert([insertionMode] {
        switch (insertionMode)
        {
        case InsertionMode::Balanced: return false;
        case InsertionMode::LowestLeaf:
        case InsertionMode::ExistingLeaf: return true;
        }
        return false;
      }());

      auto const oosResult = HandleOutOfSpaceInsertion(entityID, entityGeometry);
      if (oosResult != OutOfSpaceInsertionResult::NotHandled)
        return oosResult != OutOfSpaceInsertionResult::Denied;

      auto const entityNodeID = m_spaceIndexing.GetNodeID(entityGeometry);
      auto nodeIt = m_nodes.find(entityNodeID);
      if (nodeIt == m_nodes.end())
      {
        if (insertionMode == InsertionMode::LowestLeaf)
        {
          nodeIt = AddNode(entityNodeID);
        }
        else
        {
          nodeIt = GetParentIt(entityNodeID);
          if (nodeIt->second.IsAnyChildExist())
          {
            auto const childID = SI::GetNonDirectChildID(nodeIt->first, entityNodeID);
            auto const childGenerator = typename SI::ChildKeyGenerator(nodeIt->first);
            auto const childNodeID = childGenerator.GetChildNodeKey(childID);

            nodeIt = AddNode(childNodeID);
          }
        }
      }

      AddNodeEntity(&*nodeIt, entityID);
      UpdateMinimalNodeGeometry(&*nodeIt, detail::ConvertEntityToBox<FloatGA, GA>(entityGeometry));

#ifdef ORTHOTREE__DEBUG_CHECKS
      assert(IsEveryEntityUnique()); // Assert means: index is already added. Wrong input!
#endif

      return true;
    }

    // Insert entity into the tree with node rebalancing
    bool Insert(EntityID entityID, EA::Geometry const& entityGeometry, EntityContainerView entities)
    {
      auto const oosResult = HandleOutOfSpaceInsertion(entityID, entityGeometry);
      if (oosResult != OutOfSpaceInsertionResult::NotHandled)
        return oosResult != OutOfSpaceInsertionResult::Denied;


      // Rules:
      // 1. If the node has a child, it is already split
      // 2. Split nodes contain stucked boxes only, In other words: new elements that would be inserted in the node (but not stucked), if the node
      // has any child node, the new element should be inserted into a child.
      // 3. Rebalance push elements downward only once.

      auto const entityNodeID = m_spaceIndexing.GetNodeID(entityGeometry);
      auto nodeIt = m_nodes.find(entityNodeID);
      auto const isNonRefinable = nodeIt != m_nodes.end();
      if (nodeIt == m_nodes.end())
        nodeIt = GetParentIt(entityNodeID);

      auto const nodeValue = &*nodeIt;
      auto const entityCount = GetNodeEntityCount(nodeValue) + 1;
      auto const isOverflowed = entityCount > Base::GetMaxElementNum();
      auto const isPreviouslyOverflowed = nodeValue->second.IsAnyChildExist();
      auto const depthID = SI::GetDepthID(nodeValue->first);

      if (isNonRefinable)
        UpdateMinimalNodeGeometry(nodeValue, detail::ConvertEntityToBox<FloatGA, GA>(entityGeometry));

      // No overflow or non-refinable or max depth reached
      if ((!isPreviouslyOverflowed && !isOverflowed) || (isPreviouslyOverflowed && isNonRefinable) || depthID == Base::GetMaxDepthID())
      {
        if (!isNonRefinable)
          UpdateMinimalNodeGeometry(nodeValue, detail::ConvertEntityToBox<FloatGA, GA>(entityGeometry));
        AddNodeEntity(nodeValue, entityID);
        return true;
      }

      // Previously overflowed but now non-overflowed. Just a direct child node creation is required.
      if (isPreviouslyOverflowed)
      {
        assert(!isNonRefinable);

        nodeIt = AddNode(SI::GetDirectChildNodeID(nodeValue->first, entityNodeID));
        AddNodeEntity(&*nodeIt, entityID);
        UpdateMinimalNodeGeometry(&*nodeIt, detail::ConvertEntityToBox<FloatGA, GA>(entityGeometry));

        return true;
      }

      // Handling overflow

      assert(isOverflowed);

      auto const& originalEntityIDs = GetNodeEntities(nodeValue);

      auto mortonIDs = std::vector<typename SI::Location>(entityCount);
      auto entityIDs = std::vector<EntityID>{};
      entityIDs.reserve(entityCount);
      entityIDs.assign(originalEntityIDs.begin(), originalEntityIDs.end());
      entityIDs.emplace_back(entityID);

      auto locationsZip = detail::zip_view(mortonIDs, entityIDs);
      using ZipValue = decltype(locationsZip)::iterator::value_type;
      std::transform(entityIDs.begin(), entityIDs.end() - 1, locationsZip.begin(), [&](auto const& storedEntityID) -> ZipValue {
        return { m_spaceIndexing.GetLocation(EA::GetGeometry(entities, storedEntityID)), storedEntityID };
      });

      // new entity is may not added to the geometry container
      auto lastIt = locationsZip.end() - 1;
      *lastIt = { m_spaceIndexing.GetLocation(entityGeometry), entityID };

      auto beginIt = locationsZip.begin();

      // Non-refinable box entities
      if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
      {
        ClearNodeEntities(nodeValue->second);
      }
      else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
      {
        beginIt = std::partition(beginIt, locationsZip.end(), [&](auto const& element) { return element.GetFirst().GetDepthID() == depthID; });

        auto const isAllNonRefinable = beginIt == locationsZip.end();

        if (isAllNonRefinable && isNonRefinable)
        {
          AddNodeEntity(nodeValue, entityID);
          return true;
        }

        ClearNodeEntities(nodeValue->second);
        for (auto it = locationsZip.begin().GetSecond(); it != beginIt.GetSecond(); ++it)
          AddNodeEntity(nodeValue, *it);

        // Update parent node geometry once to avoid multiple updates
        UpdateMinimalNodeGeometry(nodeValue, detail::ConvertEntityToBox<FloatGA, GA>(entityGeometry));
      }
      else
      {
        static_assert(false);
      }

      constexpr bool IS_ELEMENT_DEPTH_SPECIFIC = (EA::GEOMETRY_TYPE != GeometryType::Point);
      using LCAC = typename SI::template LowestCommonAncestorCalculator<IS_ELEMENT_DEPTH_SPECIFIC>;

      // Child nodes
      auto const childNodeLevelID = Base::GetMaxDepthID() - depthID - 1;
      while (beginIt != locationsZip.end())
      {
        auto const nodeChecker = typename SI::ChildCheckerFixedDepth(childNodeLevelID, beginIt.GetFirst()->GetLocationID());
        auto const nextIt =
          std::partition(beginIt, locationsZip.end(), [&](auto const& element) { return nodeChecker.Test(element.GetFirst().GetLocationID()); });

        // Create child node deeper if possible
        auto lcaHelper = LCAC(*beginIt.GetFirst());
        for (auto it = std::next(beginIt.GetFirst()); it != nextIt.GetFirst(); ++it)
          lcaHelper.Add(*it);

        auto lcaNodeID = lcaHelper.GetNodeID(Base::GetMaxDepthID());
        assert(
          lcaHelper.GetLocation(Base::GetMaxDepthID()).GetDepthID() >= depthID &&
          "Existing entities are out-of-sync with the tree. Client code may have modified the geometry of the existing entities without updating "
          "the tree.");

        auto childNodeIt = AddNode(lcaNodeID);
        auto childNodeValue = &*childNodeIt;

        bool isNewEntityContained = false;

        // Insert entities to the child node
        for (auto it = beginIt.GetSecond(); it != nextIt.GetSecond(); ++it)
        {
          // New entity will be added separately, to avoid non-containment issues in InitializeMinimalNodeGeometry
          if (entityID == *it)
          {
            isNewEntityContained = true;
            continue;
          }

          AddNodeEntity(childNodeValue, *it);
        }

        // Update child node geometry. Parent node geometry is already updated, cascading is not required.
        InitializeMinimalNodeGeometry(childNodeValue, entities, false);
        if (isNewEntityContained)
        {
          AddNodeEntity(childNodeValue, entityID);
          UpdateMinimalNodeGeometry(childNodeValue, detail::ConvertEntityToBox<FloatGA, GA>(entityGeometry));
        }

        beginIt = nextIt;
      }

#ifdef ORTHOTREE__DEBUG_CHECKS
      assert(IsEveryEntityUnique()); // Assert means: index is already added. Wrong input!
#endif

      return true;
    }


    // Update id by the new bounding box information
    bool Update(EntityID entityID, EA::Geometry const& newEntityGeometry, InsertionMode insertionMode = InsertionMode::ExistingLeaf)
    {
      if constexpr (!CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
      {
        if (!IsGeometryInTree(newEntityGeometry, GA::BASE_TOLERANCE))
          return false;
      }

      if (!EraseBase<true>(entityID))
        return false;

      bool isInserted = InsertIntoLeaf(entityID, newEntityGeometry, insertionMode);
      if (!isInserted)
        ErasePostUpdate<false>(entityID); // Finish the erase if the update is failed due to out-of-space insertion.

      return isInserted;
    }

    // Update id by the new bounding box information and the erase part is aided by the old bounding box geometry data
    bool Update(
      EntityID entityID,
      EA::Geometry const& oldEntityGeometry,
      EA::Geometry const& newEntityGeometry,
      InsertionMode insertionMode = InsertionMode::ExistingLeaf)
    {
      if constexpr (CONFIG::USE_REVERSE_MAPPING)
      {
        return Update(entityID, newEntityGeometry, insertionMode);
      }
      else
      {
        if constexpr (!CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
        {
          if (!IsGeometryInTree(newEntityGeometry, GA::BASE_TOLERANCE))
            return false;
        }

        if (!EraseBase<true>(entityID, oldEntityGeometry))
          return false; // entityID was not registered previously.

        bool isInserted = InsertIntoLeaf(entityID, newEntityGeometry, insertionMode);
        if (!isInserted)
          ErasePostUpdate<false>(entityID); // Finish the erase if the update is failed due to out-of-space insertion.

        return isInserted;
      }
    }

    // Update id with rebalancing by the new bounding box information
    bool Update(EntityID entityID, EA::Geometry const& newEntityGeometry, EntityContainerView entities)
    {
      if constexpr (!CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
      {
        if (!IsGeometryInTree(newEntityGeometry, GA::BASE_TOLERANCE))
          return false;
      }

      if (!EraseBase<true>(entityID))
        return false;

      bool isInserted = Insert(entityID, newEntityGeometry, entities);
      if (!isInserted)
        ErasePostUpdate<false>(entityID); // Finish the erase if the update is failed due to out-of-space insertion.

      return isInserted;
    }

    // Update id with rebalancing by the new bounding box information and the erase part is aided by the old bounding box geometry data
    bool Update(EntityID entityID, EA::Geometry const& oldEntityGeometry, EA::Geometry const& newEntityGeometry, EntityContainerView const& entities)
    {
      if constexpr (CONFIG::USE_REVERSE_MAPPING)
      {
        return Update(entityID, newEntityGeometry, entities);
      }
      else
      {
        if constexpr (!CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
        {
          if (!IsGeometryInTree(newEntityGeometry, GA::BASE_TOLERANCE))
            return false;
        }

        if (!EraseBase<true>(entityID, oldEntityGeometry))
          return false; // entityID was not registered previously.

        auto isInserted = Insert(entityID, newEntityGeometry, entities);
        if (!isInserted)
          ErasePostUpdate<false>(entityID); // Finish the erase if the update is failed due to out-of-space insertion.

        return isInserted;
      }
    }

  public:
    struct UpdateResult
    {
      std::unordered_set<EntityID, typename EA::Hash> failedEntities;

      constexpr bool IsSuccess() const noexcept { return failedEntities.empty(); }
      constexpr explicit operator bool() const noexcept { return IsSuccess(); }
    };

  private:
    enum class BatchUpdateStatus : uint8_t
    {
      Failed,
      Stationary,
      Moved
    };

    template<typename T>
    static constexpr bool IsBatchUpdateExecModeV =
      std::same_as<std::remove_cvref_t<T>, SeqExec> || std::same_as<std::remove_cvref_t<T>, ParExec>;

    struct BatchUpdateAnyConvertible
    {
      template<typename T>
      operator T() const noexcept;
    };

    template<typename U>
    static constexpr auto CheckTwoFieldAggregateTypes(U const& u) noexcept
    {
      auto const& [a, b] = u;
      return std::bool_constant<std::convertible_to<decltype(a), EntityID> && std::convertible_to<decltype(b), EntityGeometry>>{};
    }

    template<typename T>
    static consteval bool IsBatchUpdatePairElementImpl() noexcept
    {
      using V = std::remove_cvref_t<T>;
      if constexpr (std::same_as<V, EntityID> || std::convertible_to<V, EntityGeometry>)
        return false;
      else if constexpr (requires(V const& v) {
                           { v.first } -> std::convertible_to<EntityID>;
                           { v.second } -> std::convertible_to<EntityGeometry>;
                         })
        return true;
      else if constexpr (requires { std::tuple_size<V>::value; })
      {
        if constexpr (std::tuple_size<V>::value == 2)
        {
          return std::convertible_to<std::tuple_element_t<0, V>, EntityID> &&
                 std::convertible_to<std::tuple_element_t<1, V>, EntityGeometry>;
        }
        else
        {
          return false;
        }
      }
      else if constexpr (
        std::is_aggregate_v<V> && !std::is_array_v<V> && !std::is_union_v<V> &&
        requires { V{ std::declval<EntityID>(), std::declval<EntityGeometry>() }; } &&
        !requires { V{ std::declval<EntityID>(), std::declval<EntityGeometry>(), BatchUpdateAnyConvertible{} }; })
      {
        return decltype(CheckTwoFieldAggregateTypes(std::declval<V const&>()))::value;
      }
      else
        return false;
    }

    template<typename T>
    static constexpr bool IsBatchUpdatePairElementV = IsBatchUpdatePairElementImpl<T>();

    template<typename TRange>
    static consteval bool IsBatchUpdateIdRangeImpl() noexcept
    {
      if constexpr (!std::ranges::input_range<TRange> || std::same_as<std::remove_cvref_t<TRange>, EntityID>)
        return false;
      else
      {
        using ValueT = std::remove_cvref_t<std::ranges::range_value_t<TRange>>;
        return std::same_as<ValueT, EntityID> ||
               (std::convertible_to<ValueT, EntityID> && !std::convertible_to<ValueT, EntityGeometry> &&
                !(EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed && std::convertible_to<ValueT, Entity>));
      }
    }

    template<typename TRange>
    static constexpr bool IsBatchUpdateIdRangeV = IsBatchUpdateIdRangeImpl<TRange>();

    template<typename TRange>
    static consteval bool IsBatchUpdateEntityRangeImpl() noexcept
    {
      if constexpr (!std::ranges::input_range<TRange> || std::same_as<std::remove_cvref_t<TRange>, EntityID> || IsBatchUpdateIdRangeV<TRange>)
        return false;
      else
      {
        using ValueT = std::remove_cvref_t<std::ranges::range_value_t<TRange>>;
        return (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed && std::convertible_to<ValueT, Entity>) ||
               (EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed && std::ranges::contiguous_range<TRange> &&
                (std::convertible_to<ValueT, EntityGeometry> || std::same_as<ValueT, Entity>)) ||
               IsBatchUpdatePairElementV<ValueT>;
      }
    }

    template<typename TRange>
    static constexpr bool IsBatchUpdateEntityRangeV = IsBatchUpdateEntityRangeImpl<TRange>();

    void RecomputeDirtyMBRs(std::vector<NodeID> const& initialDirtyNodes, auto&& getEffectiveGeometry)
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        if (initialDirtyNodes.empty())
          return;

        auto dirtyByDepth = std::vector<std::vector<NodeID>>(Base::GetDepthNo());
        auto dirtySet = std::unordered_set<NodeID, detail::SentinelMortonHash<NodeID>>{};
        dirtySet.reserve(std::min(initialDirtyNodes.size(), m_nodes.size()));

        auto const markDirty = [&](NodeIDCR nodeID) {
          if (dirtySet.insert(nodeID).second)
            dirtyByDepth[SI::GetDepthID(nodeID)].push_back(nodeID);
        };

        for (auto const& nodeID : initialDirtyNodes)
          markDirty(nodeID);

        for (depth_t depth = Base::GetDepthNo(); depth-- > 0;)
        {
          for (auto const& nodeID : dirtyByDepth[depth])
          {
            auto nodeIt = m_nodes.find(nodeID);
            if (nodeIt == m_nodes.end())
              continue;

            auto const& entities = GetNodeEntities(&*nodeIt);
            auto const& children = GetNodeChildren(&*nodeIt);
            auto& nodeGeometry = nodeIt->second.GetGeometry();
            bool const wasInitialized = IsNodeGeometryInitialized(nodeGeometry);

            if (entities.empty() && children.empty())
            {
              if (wasInitialized)
              {
                InitNodeGeometry(&*nodeIt);
                if (nodeID != GetRootNodeID())
                {
                  auto parentIt = GetParentIt(nodeID);
                  if (parentIt != m_nodes.end())
                    markDirty(parentIt->first);
                }
              }
              continue;
            }

            NodeBox newBox = FloatGA::MakeBoxInverted();
            for (auto const& entityID : entities)
              detail::UniteInBox<FloatGA, GA>(newBox, getEffectiveGeometry(entityID));

            for (auto const& childNodeID : children)
            {
              auto const childNodeValue = GetNodeValue(childNodeID);
              if (IsNodeGeometryInitialized(childNodeValue->second.GetGeometry()))
                FloatGA::UniteBoxes(newBox, GetNodeBox(childNodeValue));
            }

            bool isChanged = !wasInitialized;
            if (wasInitialized)
            {
              auto const oldBox = FloatGA::MakeBox(nodeGeometry.minPoint, FloatGA::Add(nodeGeometry.minPoint, nodeGeometry.size));
              isChanged = !FloatGA::AreBoxesEqualExact(oldBox, newBox);
            }

            if (isChanged)
            {
              nodeGeometry = { FloatGA::GetBoxMinPoint(newBox), FloatGA::GetBoxSize(newBox) };
              if (nodeID != GetRootNodeID())
              {
                auto parentIt = GetParentIt(nodeID);
                if (parentIt != m_nodes.end())
                  markDirty(parentIt->first);
              }
            }
          }
        }
      }
    }

    void RefreshRootBox(auto&& getEffectiveGeometry)
    {
      if constexpr (
        CONFIG::ALLOW_OUT_OF_SPACE_INSERTION &&
        (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None || CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint))
      {
        auto rootNodeValue = GetMutableRootNodeValue();
        NodeBox rootBox = FloatGA::MakeBox();
        if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
        {
          auto const& minPt = Base::GetTreeBoxNominalMinPoint();
          auto const& sz = Base::GetTreeBoxNominalSize();
          rootBox = FloatGA::MakeBox(minPt, FloatGA::Add(minPt, sz));
        }
        else
        {
          auto const nodeCenter = m_spaceIndexing.CalculateNodeCenter(GetRootNodeID());
          auto const nominalMin = FloatGA::Subtract(nodeCenter, Base::GetNodeSize(1));
          auto const nominalSize = FloatGA::Multiply(m_spaceIndexing.GetSize(), TFloatScalar(CONFIG::LOOSE_FACTOR));
          rootBox = FloatGA::MakeBox(nominalMin, FloatGA::Add(nominalMin, nominalSize));
        }

        for (auto const& entityID : GetNodeEntities(rootNodeValue))
          detail::UniteInBox<FloatGA, GA>(rootBox, getEffectiveGeometry(entityID));

        if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
        {
          Base::SetRealTreeMinPoint(FloatGA::GetBoxMinPoint(rootBox));
          Base::SetTreeSize(FloatGA::GetBoxSize(rootBox));
        }
        else
        {
          rootNodeValue->second.GetGeometry() = FloatGA::GetBoxMinPoint(rootBox);
          Base::SetTreeSize(FloatGA::GetBoxSize(rootBox));
        }
      }
    }

    template<typename TEntry, typename TGetEntryGeometry, typename TGetEffectiveGeometry, typename TExecMode>
    UpdateResult ExecuteBatchUpdate(
      std::vector<TEntry>& entries,
      TGetEntryGeometry&& getEntryGeometry,
      TGetEffectiveGeometry&& getEffectiveGeometry,
      [[maybe_unused]] TExecMode execMode)
    {
      using Location = typename SI::Location;

      auto result = UpdateResult{};
      auto const entryCount = entries.size();
      if (entryCount == 0)
        return result;

      // Classify each entry in parallel (read-only over m_nodes / m_spaceIndexing)
      auto const indices = detail::SequenceView<std::size_t>(0, entryCount);
      ORTHOTREE_EXEC_POL_DEF(epc); // GCC 11.3
      std::for_each(ORTHOTREE_EXEC_POL_ADD(epc) indices.begin(), indices.end(), [&](std::size_t idx) {
        auto& entry = entries[idx];
        if (!SI::IsValidKey(entry.oldNodeID))
        {
          entry.status = BatchUpdateStatus::Failed;
          return;
        }

        auto const oldNodeIt = m_nodes.find(entry.oldNodeID);
        if (oldNodeIt == m_nodes.end())
        {
          entry.status = BatchUpdateStatus::Failed;
          return;
        }

        entry.newLocation = m_spaceIndexing.GetLocation(getEntryGeometry(idx));
        if constexpr (!CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
        {
          if (entry.newLocation.GetDepthID() == INVALID_DEPTH)
          {
            entry.status = BatchUpdateStatus::Failed;
            return;
          }
        }

        auto const newNodeID = m_spaceIndexing.GetNodeID(entry.newLocation);
        bool const isSameNode =
          (entry.oldNodeID == newNodeID) || (!oldNodeIt->second.IsAnyChildExist() && SI::IsParentKey(newNodeID, entry.oldNodeID));
        entry.status = isSameNode ? BatchUpdateStatus::Stationary : BatchUpdateStatus::Moved;
      });

      struct RemovedItem
      {
        NodeID oldNodeID;
        EntityID id;
      };

      bool rootTouched = false;
      auto dirtyNodes = std::vector<NodeID>{};
      auto movedBuffer = std::vector<BulkEntityLocation>{};
      auto removedItems = std::vector<RemovedItem>{};

      auto const rootNodeID = GetRootNodeID();
      for (std::size_t idx = 0; idx < entryCount; ++idx)
      {
        auto const& entry = entries[idx];
        if (entry.status == BatchUpdateStatus::Failed)
        {
          result.failedEntities.insert(entry.id);
        }
        else if (entry.status == BatchUpdateStatus::Stationary)
        {
          if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
            dirtyNodes.push_back(entry.oldNodeID);
          if (entry.oldNodeID == rootNodeID)
            rootTouched = true;
        }
        else // Moved
        {
          movedBuffer.push_back({ entry.newLocation, entry.id });
          removedItems.push_back({ entry.oldNodeID, entry.id });
        }
      }

      if (!movedBuffer.empty())
      {
        std::sort(removedItems.begin(), removedItems.end(), [](RemovedItem const& a, RemovedItem const& b) noexcept {
          if constexpr (SI::IS_LINEAR_TREE)
            return a.oldNodeID < b.oldNodeID;
          else
            return bitset_arithmetic_compare{}(a.oldNodeID, b.oldNodeID);
        });

        auto touchedSourceNodes = std::vector<NodeID>{};

        // Step 1: Compact all touched source nodes in a single pass per node (zero per-node vector allocations)
        for (std::size_t runBegin = 0; runBegin < removedItems.size();)
        {
          auto const oldNodeID = removedItems[runBegin].oldNodeID;
          std::size_t runEnd = runBegin + 1;
          while (runEnd < removedItems.size() && removedItems[runEnd].oldNodeID == oldNodeID)
            ++runEnd;

          touchedSourceNodes.push_back(oldNodeID);

          auto nodeIt = m_nodes.find(oldNodeID);
          if (nodeIt != m_nodes.end())
          {
            auto& node = nodeIt->second;
            auto& seg = node.GetEntities();
            auto const segSize = seg.size();
            auto const remCount = runEnd - runBegin;

            if (oldNodeID == rootNodeID)
              rootTouched = true;

            if (remCount >= segSize)
            {
              ClearNodeEntities(node);
            }
            else if (remCount == 1)
            {
              RemoveNodeEntity(node, removedItems[runBegin].id);
            }
            else if (remCount <= 8 || segSize <= 32)
            {
              std::size_t writeIdx = 0;
              for (std::size_t readIdx = 0; readIdx < segSize; ++readIdx)
              {
                auto const id = seg[readIdx];
                bool isRemoved = false;
                for (std::size_t r = runBegin; r < runEnd; ++r)
                {
                  if (removedItems[r].id == id)
                  {
                    isRemoved = true;
                    break;
                  }
                }
                if (!isRemoved)
                {
                  if (writeIdx != readIdx)
                    seg[writeIdx] = id;
                  ++writeIdx;
                }
              }
              if (writeIdx < segSize)
                ResizeNodeEntities(node, writeIdx);
            }
            else
            {
              auto removedSet = std::unordered_set<EntityID, typename EA::Hash>{};
              removedSet.reserve(remCount);
              for (std::size_t r = runBegin; r < runEnd; ++r)
                removedSet.insert(removedItems[r].id);

              std::size_t writeIdx = 0;
              for (std::size_t readIdx = 0; readIdx < segSize; ++readIdx)
              {
                auto const id = seg[readIdx];
                if (!removedSet.contains(id))
                {
                  if (writeIdx != readIdx)
                    seg[writeIdx] = id;
                  ++writeIdx;
                }
              }
              if (writeIdx < segSize)
                ResizeNodeEntities(node, writeIdx);
            }
          }

          runBegin = runEnd;
        }

        // Step 2: Prune newly emptied non-root nodes bottom-up and mark surviving ancestors dirty
        for (auto const& oldNodeID : touchedSourceNodes)
        {
          auto nodeIt = m_nodes.find(oldNodeID);
          if (nodeIt == m_nodes.end())
            continue;

          auto const survivorNodeID = RemoveNodeIfPossibleAndReturnSurvivor(nodeIt);
          if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
            dirtyNodes.push_back(survivorNodeID);
        }

        // Step 3: Batch re-insert moved entities using existing-tree-aware clustering pipeline
        InsertEntityLocations<true>(
          std::span<BulkEntityLocation>(movedBuffer),
          [&](Location const&, NodeIDCR touchedNodeID, std::size_t) {
            if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
              dirtyNodes.push_back(touchedNodeID);
            if (touchedNodeID == rootNodeID)
              rootTouched = true;
          },
          [&](NodeIDCR lcaNodeID) {
            if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
              dirtyNodes.push_back(lcaNodeID);
          });
      }

      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
        RecomputeDirtyMBRs(dirtyNodes, getEffectiveGeometry);

      if (rootTouched)
        RefreshRootBox(getEffectiveGeometry);

#ifdef ORTHOTREE__DEBUG_CHECKS
      assert(IsEveryEntityUnique());
#endif

      return result;
    }

  public:
    // Batch update entities from a range of updated geometries/pairs/entities.
    // Accepted updatedEntities containers:
    // - Contiguous range of EA::Geometry or EA::Entity (non-keyed; index i updates EntityID(i))
    // - Range of EA::Entity (EntityKeyed)
    // - Range of [EntityID, EA::Geometry] pairs/tuples (any EntityIdStrategy)
    // Duplicate EntityIDs in the batch follow last-write-wins semantics.
    // Returns UpdateResult containing any failed EntityIDs (convertible to bool for success check).
    template<typename TExecMode = SeqExec>
    UpdateResult Update(auto&& updatedEntities, EA::EntityContainerView existingEntities, TExecMode execMode = {})
      requires(IsBatchUpdateEntityRangeV<decltype(updatedEntities)> && IsBatchUpdateExecModeV<TExecMode>)
    {
      using RangeT = decltype(updatedEntities);
      using ValueT = std::remove_cvref_t<std::ranges::range_value_t<RangeT>>;
      using Location = typename SI::Location;

      constexpr bool IS_CONTIGUOUS_GEOMETRY_RANGE =
        (EA::ENTITY_ID_STRATEGY != EntityIdStrategy::EntityKeyed) &&
        std::ranges::contiguous_range<RangeT> &&
        (std::convertible_to<ValueT, EntityGeometry> || std::same_as<ValueT, Entity>);

      if constexpr (IS_CONTIGUOUS_GEOMETRY_RANGE)
      {
        auto const count = std::ranges::size(updatedEntities);
        if (count == 0)
          return {};

        if (m_nodes.empty())
        {
          auto result = UpdateResult{};
          result.failedEntities.reserve(count);
          for (std::size_t i = 0; i < count; ++i)
            result.failedEntities.insert(static_cast<EntityID>(i));
          return result;
        }

        constexpr bool IS_DIRECT_GEOMETRY = std::same_as<ValueT, EntityGeometry>;
        constexpr bool IS_DIRECT_ENTITY = !IS_DIRECT_GEOMETRY && std::same_as<ValueT, Entity>;
        struct ContiguousEntry
        {
          EntityID id{};
          NodeID oldNodeID{};
          Location newLocation{};
          BatchUpdateStatus status = BatchUpdateStatus::Failed;
        };

        auto entries = std::vector<ContiguousEntry>(count);
        auto convertedGeometries = std::conditional_t<IS_DIRECT_GEOMETRY || IS_DIRECT_ENTITY, std::monostate, std::vector<EntityGeometry>>{};
        if constexpr (!IS_DIRECT_GEOMETRY && !IS_DIRECT_ENTITY)
        {
          convertedGeometries.resize(count);
          auto const* dataPtr = std::ranges::data(updatedEntities);
          for (std::size_t i = 0; i < count; ++i)
            convertedGeometries[i] = static_cast<EntityGeometry>(dataPtr[i]);
        }

        auto const indices = detail::SequenceView<std::size_t>(0, count);
        ORTHOTREE_EXEC_POL_DEF(epi); // GCC 11.3
        std::for_each(ORTHOTREE_EXEC_POL_ADD(epi) indices.begin(), indices.end(), [&](std::size_t i) {
          entries[i].id = static_cast<EntityID>(i);
          if constexpr (CONFIG::USE_REVERSE_MAPPING)
          {
            auto const pNodeID = detail::get_if(m_reverseMap, entries[i].id);
            entries[i].oldNodeID = (pNodeID && *pNodeID != GetNoneNodeID()) ? *pNodeID : GetNoneNodeID();
          }
          else
          {
            entries[i].oldNodeID = GetNoneNodeID();
          }
        });

        if constexpr (!CONFIG::USE_REVERSE_MAPPING)
        {
          for (auto const& [nodeID, node] : m_nodes)
          {
            for (auto const entityID : node.GetEntities())
            {
              auto const idx = static_cast<std::size_t>(entityID);
              if (idx < count)
                entries[idx].oldNodeID = nodeID;
            }
          }
        }

        auto const getEntryGeom = [&](std::size_t idx) -> EntityGeometry const& {
          if constexpr (IS_DIRECT_GEOMETRY)
            return std::ranges::data(updatedEntities)[idx];
          else if constexpr (IS_DIRECT_ENTITY)
            return EA::GetGeometry(std::ranges::data(updatedEntities)[idx]);
          else
            return convertedGeometries[idx];
        };

        auto const getEffectiveGeom = [&](EntityID entityID) -> EntityGeometry const& {
          auto const idx = static_cast<std::size_t>(entityID);
          if (idx < count && entries[idx].status != BatchUpdateStatus::Failed)
            return getEntryGeom(idx);
          return EA::GetGeometry(existingEntities, entityID);
        };

        return ExecuteBatchUpdate(entries, getEntryGeom, getEffectiveGeom, execMode);
      }
      else
      {
        struct SparseEntry
        {
          EntityID id;
          EntityGeometry geometry;
          NodeID oldNodeID;
          Location newLocation;
          BatchUpdateStatus status;
        };

        auto entries = std::vector<SparseEntry>{};
        auto indexById = std::unordered_map<EntityID, std::size_t, typename EA::Hash>{};
        if constexpr (std::ranges::sized_range<RangeT>)
        {
          auto const sz = std::ranges::size(updatedEntities);
          if (sz == 0)
            return {};
          entries.reserve(sz);
          indexById.reserve(sz);
        }

        auto extractIdAndGeom = [](auto const& item) noexcept -> std::pair<EntityID, EntityGeometry> {
          if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed && std::same_as<ValueT, Entity>)
            return { EA::GetEntityID(item), EA::GetGeometry(item) };
          else if constexpr (requires(ValueT const& v) {
                               { v.first } -> std::convertible_to<EntityID>;
                               { v.second } -> std::convertible_to<EntityGeometry>;
                             })
            return { static_cast<EntityID>(item.first), static_cast<EntityGeometry>(item.second) };
          else if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed && std::convertible_to<ValueT, Entity>)
          {
            Entity converted(item);
            return { EA::GetEntityID(converted), EA::GetGeometry(converted) };
          }
          else
          {
            auto const& [entityID, entityGeometry] = item;
            return { static_cast<EntityID>(entityID), static_cast<EntityGeometry>(entityGeometry) };
          }
        };

        for (auto const& item : updatedEntities)
        {
          auto [id, geom] = extractIdAndGeom(item);
          auto const [it, isInserted] = indexById.try_emplace(id, entries.size());
          if (isInserted)
            entries.push_back(SparseEntry{ id, std::move(geom), GetNoneNodeID(), Location{}, BatchUpdateStatus::Failed });
          else
            entries[it->second].geometry = std::move(geom);
        }

        if (entries.empty())
          return {};

        if (m_nodes.empty())
        {
          auto result = UpdateResult{};
          result.failedEntities.reserve(entries.size());
          for (auto const& entry : entries)
            result.failedEntities.insert(entry.id);
          return result;
        }

        if constexpr (CONFIG::USE_REVERSE_MAPPING)
        {
          ORTHOTREE_EXEC_POL_DEF(epr); // GCC 11.3
          std::for_each(ORTHOTREE_EXEC_POL_ADD(epr) entries.begin(), entries.end(), [&](SparseEntry& entry) {
            auto const pNodeID = detail::get_if(m_reverseMap, entry.id);
            entry.oldNodeID = (pNodeID && *pNodeID != GetNoneNodeID()) ? *pNodeID : GetNoneNodeID();
          });
        }
        else
        {
          for (auto const& [nodeID, node] : m_nodes)
          {
            for (auto const entityID : node.GetEntities())
            {
              if (auto const it = indexById.find(entityID); it != indexById.end())
                entries[it->second].oldNodeID = nodeID;
            }
          }
        }

        auto const getEntryGeom = [&](std::size_t idx) -> EntityGeometry const& { return entries[idx].geometry; };
        auto const getEffectiveGeom = [&](EntityID entityID) -> EntityGeometry const& {
          if (auto const it = indexById.find(entityID); it != indexById.end() && entries[it->second].status != BatchUpdateStatus::Failed)
            return entries[it->second].geometry;
          return EA::GetGeometry(existingEntities, entityID);
        };

        return ExecuteBatchUpdate(entries, getEntryGeom, getEffectiveGeom, execMode);
      }
    }

    // Batch update entities by their EntityIDs using geometries already updated in `entities`.
    // Duplicate EntityIDs in the batch are deduplicated.
    // Returns UpdateResult containing any failed EntityIDs (convertible to bool for success check).
    // Note: Because `entities` has already been mutated by the caller, if CONFIG::ALLOW_OUT_OF_SPACE_INSERTION == false
    // and CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR, any failed out-of-space entity whose sibling triggers
    // an MBR recomputation on the same node will have its current `entities` geometry read. For atomic rollback + exact MBRs
    // on out-of-space rejection, use the sparse [EntityID, Geometry] Update overload or OrthoTreeManaged::Update.
    template<typename TExecMode = SeqExec>
    UpdateResult Update(auto&& updatedEntityIDs, EA::EntityContainerView entities, TExecMode execMode = {})
      requires(IsBatchUpdateIdRangeV<decltype(updatedEntityIDs)> && IsBatchUpdateExecModeV<TExecMode>)
    {
      using RangeT = decltype(updatedEntityIDs);
      using Location = typename SI::Location;

      struct IdEntry
      {
        EntityID id{};
        NodeID oldNodeID{};
        Location newLocation{};
        BatchUpdateStatus status = BatchUpdateStatus::Failed;
      };

      auto entries = std::vector<IdEntry>{};
      auto indexById = std::unordered_map<EntityID, std::size_t, typename EA::Hash>{};
      if constexpr (std::ranges::sized_range<RangeT>)
      {
        auto const sz = std::ranges::size(updatedEntityIDs);
        if (sz == 0)
          return {};
        entries.reserve(sz);
        indexById.reserve(sz);
      }

      for (auto const& rawId : updatedEntityIDs)
      {
        auto const id = static_cast<EntityID>(rawId);
        if (indexById.try_emplace(id, entries.size()).second)
          entries.push_back(IdEntry{ id, GetNoneNodeID(), Location{}, BatchUpdateStatus::Failed });
      }

      if (entries.empty())
        return {};

      if (m_nodes.empty())
      {
        auto result = UpdateResult{};
        result.failedEntities.reserve(entries.size());
        for (auto const& entry : entries)
          result.failedEntities.insert(entry.id);
        return result;
      }

      if constexpr (CONFIG::USE_REVERSE_MAPPING)
      {
        ORTHOTREE_EXEC_POL_DEF(epr); // GCC 11.3
        std::for_each(ORTHOTREE_EXEC_POL_ADD(epr) entries.begin(), entries.end(), [&](IdEntry& entry) {
          auto const pNodeID = detail::get_if(m_reverseMap, entry.id);
          entry.oldNodeID = (pNodeID && *pNodeID != GetNoneNodeID()) ? *pNodeID : GetNoneNodeID();
        });
      }
      else
      {
        for (auto const& [nodeID, node] : m_nodes)
        {
          for (auto const entityID : node.GetEntities())
          {
            if (auto const it = indexById.find(entityID); it != indexById.end())
              entries[it->second].oldNodeID = nodeID;
          }
        }
      }

      auto const getEntryGeom = [&](std::size_t idx) -> EntityGeometry const& { return EA::GetGeometry(entities, entries[idx].id); };
      auto const getEffectiveGeom = [&](EntityID entityID) -> EntityGeometry const& { return EA::GetGeometry(entities, entityID); };

      return ExecuteBatchUpdate(entries, getEntryGeom, getEffectiveGeom, execMode);
    }

    // Update all element which are in the given hash-table. Use with std::move
    template<typename TExecMode = SeqExec>
    void UpdateIndexes(
      std::unordered_map<EntityID, std::conditional_t<EA::ENTITY_ID_STRATEGY == EntityIdStrategy::ContiguousIndex, EntityID, std::optional<EntityID>>> updateMap,
      TExecMode execMode = {})
    {
      auto const updateMapEndIterator = updateMap.end();

      auto const UpdateNode = [&](Node& node) -> std::size_t {
        auto& entityIDs = node.GetEntities();
        auto entityNo = entityIDs.size();
        for (std::size_t i = 0; i < entityNo; ++i)
        {
          auto it = updateMap.find(entityIDs[i]);
          if (it == updateMapEndIterator)
            continue;

          if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::ContiguousIndex)
          {
            entityIDs[i] = it->second;
          }
          else
          {
            if (it->second)
              entityIDs[i] = *it->second;
            else
            {
              --entityNo;
              entityIDs[i] = entityIDs[entityNo];
              --i;
            }
          }
          if constexpr (std::is_same_v<TExecMode, SeqExec>)
            updateMap.erase(it);
        }

        return entityNo;
      };

      if constexpr (CONFIG::USE_REVERSE_MAPPING)
      {
        auto nodeSet = std::unordered_set<NodeID>{};
        std::vector<EntityID> oldKeysToInvalidate;
        std::vector<std::pair<EntityID, NodeID>> newMappings;
        oldKeysToInvalidate.reserve(updateMap.size());
        newMappings.reserve(updateMap.size());

        for (auto const& [oldEntityID, newEntityID] : updateMap)
        {
          auto const pNodeID = detail::get_if(m_reverseMap, oldEntityID);
          if (!pNodeID || *pNodeID == GetNoneNodeID())
            continue;

          auto const nodeID = *pNodeID;
          nodeSet.emplace(nodeID);
          oldKeysToInvalidate.push_back(oldEntityID);

          if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::ContiguousIndex)
          {
            newMappings.emplace_back(newEntityID, nodeID);
          }
          else if (newEntityID)
          {
            newMappings.emplace_back(*newEntityID, nodeID);
          }
        }

        // Invalidate/erase old keys before inserting new keys so swaps/chains are order-independent.
        for (auto const oldEntityID : oldKeysToInvalidate)
        {
          if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
            detail::erase(m_reverseMap, oldEntityID);
          else
            detail::set(m_reverseMap, oldEntityID, GetNoneNodeID());
        }

        for (auto const& [newEntityID, nodeID] : newMappings)
          UpdateReverseMap(newEntityID, nodeID);

        std::vector<Node*> targetNodes;
        targetNodes.reserve(nodeSet.size());
        for (auto const nodeID : nodeSet)
        {
          if (auto nodeIt = m_nodes.find(nodeID); nodeIt != m_nodes.end())
            targetNodes.push_back(&nodeIt->second);
        }

        if constexpr (std::is_same_v<TExecMode, SeqExec>)
        {
          for (Node* nodePtr : targetNodes)
          {
            auto const entityNo = UpdateNode(*nodePtr);
            if constexpr (EA::ENTITY_ID_STRATEGY != EntityIdStrategy::ContiguousIndex)
            {
              if (entityNo < nodePtr->GetEntitiesSize())
                ResizeNodeEntities(*nodePtr, entityNo);
            }
          }
        }
        else
        {
          auto newSizes = std::vector<std::size_t>(targetNodes.size());
          auto const indices = detail::SequenceView<std::size_t>(0, targetNodes.size());
          ORTHOTREE_EXEC_POL_DEF(ep);
          std::for_each(ORTHOTREE_EXEC_POL_ADD(ep) indices.begin(), indices.end(), [&](std::size_t idx) {
            newSizes[idx] = UpdateNode(*targetNodes[idx]);
          });
          if constexpr (EA::ENTITY_ID_STRATEGY != EntityIdStrategy::ContiguousIndex)
          {
            for (std::size_t idx = 0; idx < targetNodes.size(); ++idx)
            {
              if (newSizes[idx] < targetNodes[idx]->GetEntitiesSize())
                ResizeNodeEntities(*targetNodes[idx], newSizes[idx]);
            }
          }
        }
      }
      else
      {
        if constexpr (std::is_same_v<TExecMode, SeqExec>)
        {
          for (auto& [_, node] : m_nodes)
          {
            auto const entityNo = UpdateNode(node);
            if constexpr (EA::ENTITY_ID_STRATEGY != EntityIdStrategy::ContiguousIndex)
            {
              if (entityNo < node.GetEntitiesSize())
                ResizeNodeEntities(node, entityNo);
            }
          }
        }
        else
        {
          std::vector<Node*> targetNodes;
          targetNodes.reserve(m_nodes.size());
          for (auto& [_, node] : m_nodes)
            targetNodes.push_back(&node);

          auto newSizes = std::vector<std::size_t>(targetNodes.size());
          auto const indices = detail::SequenceView<std::size_t>(0, targetNodes.size());
          ORTHOTREE_EXEC_POL_DEF(ep);
          std::for_each(ORTHOTREE_EXEC_POL_ADD(ep) indices.begin(), indices.end(), [&](std::size_t idx) {
            newSizes[idx] = UpdateNode(*targetNodes[idx]);
          });
          if constexpr (EA::ENTITY_ID_STRATEGY != EntityIdStrategy::ContiguousIndex)
          {
            for (std::size_t idx = 0; idx < targetNodes.size(); ++idx)
            {
              if (newSizes[idx] < targetNodes[idx]->GetEntitiesSize())
                ResizeNodeEntities(*targetNodes[idx], newSizes[idx]);
            }
          }
        }
      }

#ifdef ORTHOTREE__DEBUG_CHECKS
      assert(IsEveryEntityUnique()); // Assert means: index replacements causes that multiple object has the same id. Wrong input!
#endif
    }

    // Reset the tree
    void Reset() noexcept
    {
      m_nodes.clear();
      if constexpr (CONFIG::USE_REVERSE_MAPPING)
      {
        detail::clear(m_reverseMap);
      }
      m_memoryResource.Reset();
      m_spaceIndexing = {};
    }


    // Remove all elements and ids, except Root
    void Clear() noexcept
    {
      if (m_nodes.empty())
        return;

      if constexpr (CONFIG::USE_REVERSE_MAPPING)
        detail::clear(m_reverseMap);

      m_memoryResource.Reset();
      m_memoryResource.Init();

      if constexpr (CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
      {
        if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
        {
          Base::SetRealTreeMinPoint(m_spaceIndexing.GetMinPoint());
          Base::SetTreeSize(m_spaceIndexing.GetSize());
        }
        else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
        {
          Base::SetTreeSize(FloatGA::Multiply(m_spaceIndexing.GetSize(), TFloatScalar(CONFIG::LOOSE_FACTOR)));
        }
      }

      m_nodes.clear();
      m_nodes.emplace(CreateNode(GetRootNodeID()));
    }


    // Move the whole tree with a std::vector of the movement
    template<typename TExecMode = SeqExec>
    void Move(TVector const& moveVector, TExecMode execMode = {})
    {
      auto const moveF = detail::ConvertPoint<FloatGA, GA>(moveVector);
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint || CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        ORTHOTREE_EXEC_POL_DEF(ep); // GCC 11.3
        std::for_each(ORTHOTREE_EXEC_POL_ADD(ep) m_nodes.begin(), m_nodes.end(), [&moveF](auto& pairKeyNode) {
          if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
          {
            auto& minPoint = pairKeyNode.second.GetGeometry();
            FloatGA::MovePoint(minPoint, moveF);
          }
          else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
          {
            auto& box = pairKeyNode.second.GetGeometry();
            FloatGA::MovePoint(box.minPoint, moveF);
          }
        });
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE != NodeGeometryStorage::None)
      {
        static_assert(false, "Unsupported NODE_GEOMETRY_STORAGE value!");
      }

      Base::MoveTreeBox(moveF);
      m_spaceIndexing.Move(moveVector);
    }

  private:
    NodeID RemoveNodeIfPossibleAndReturnSurvivor(auto nodeIt)
    {
      while (true)
      {
        auto& [nodeID, node] = *nodeIt;
        if (nodeID == GetRootNodeID())
          return nodeID;

        if (node.IsAnyChildExist() || !IsNodeEntitiesEmpty(&*nodeIt))
          return nodeID;

        m_memoryResource.Deallocate(node.GetEntitySegment());
        auto parentNodeIt = GetParentIt(nodeID);

        auto& [parentNodeID, parentNode] = *parentNodeIt;
        parentNode.UnlinkChild(SI::GetNonDirectChildID(parentNodeID, nodeID));
        m_nodes.erase(nodeIt);

        nodeIt = parentNodeIt;
      }
    }

    void RemoveNodeIfPossible(auto nodeIt) { RemoveNodeIfPossibleAndReturnSurvivor(nodeIt); }

    void DecreaseEntityIDs([[maybe_unused]] EntityID entityID) noexcept
    {
      if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::ContiguousIndex)
      {
        for (auto& [_, node] : m_nodes)
          node.DecreaseEntityIDs(entityID);

        if constexpr (CONFIG::USE_REVERSE_MAPPING && EA::ENTITY_ID_STRATEGY == EntityIdStrategy::ContiguousIndex)
          detail::decrementKeys(m_reverseMap, entityID);
      }
    }

    template<bool IS_PART_OF_UPDATE = false>
    constexpr void ErasePostUpdate(EntityID entityID)
    {
      if constexpr (IS_PART_OF_UPDATE)
      {
        if constexpr (CONFIG::USE_REVERSE_MAPPING)
        {
          if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
            detail::erase(m_reverseMap, entityID);
          else if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::StableIndex)
            detail::set(m_reverseMap, entityID, GetNoneNodeID());
        }
      }
      else
      {
        if constexpr (EA::ENTITY_ID_STRATEGY == EntityIdStrategy::ContiguousIndex)
          DecreaseEntityIDs(entityID);
        else if constexpr (CONFIG::USE_REVERSE_MAPPING && EA::ENTITY_ID_STRATEGY == EntityIdStrategy::EntityKeyed)
          detail::erase(m_reverseMap, entityID);
        else if constexpr (CONFIG::USE_REVERSE_MAPPING && EA::ENTITY_ID_STRATEGY == EntityIdStrategy::StableIndex)
          detail::set(m_reverseMap, entityID, GetNoneNodeID());
      }
    }

    template<bool IS_PART_OF_UPDATE = false>
    constexpr bool EraseBase(EntityID entityID)
    {
      bool isErased = false;

      if constexpr (CONFIG::USE_REVERSE_MAPPING)
      {
        auto pNodeID = detail::get_if(m_reverseMap, entityID);
        if (!pNodeID || *pNodeID == GetNoneNodeID())
          return false;

        auto nodeIt = m_nodes.find(*pNodeID);
        if (nodeIt == m_nodes.end() || !RemoveNodeEntity(nodeIt->second, entityID))
          return false;

        RemoveNodeIfPossible(nodeIt);
        isErased = true;
      }
      else
      {
        for (auto nodeIt = m_nodes.begin(); nodeIt != m_nodes.end(); ++nodeIt)
        {
          if (!RemoveNodeEntity(nodeIt->second, entityID))
            continue;

          isErased = true;
          RemoveNodeIfPossible(nodeIt);
          break;
        }
      }

      if (!isErased)
        return false;

      ErasePostUpdate<IS_PART_OF_UPDATE>(entityID);
      return true;
    }

    template<bool IS_PART_OF_UPDATE = false>
    constexpr bool EraseBase(EntityID entityID, EA::Geometry const& entityGeometry)
    {
      auto nodeIt = GetNodeIt(entityGeometry);
      if (nodeIt == m_nodes.end())
        return false; // entity's geometry is not in the handled space

      // entityID may be in a parent node, so we need to check all the way up to the root
      while (!RemoveNodeEntity(nodeIt->second, entityID))
      {
        nodeIt = GetParentIt(nodeIt->first);
        if (nodeIt == m_nodes.end())
          return false; // entity is not in the tree
      }

      RemoveNodeIfPossible(nodeIt);
      ErasePostUpdate<IS_PART_OF_UPDATE>(entityID);
      return true;
    }

  public: // Entity handling
    // Erase entity via reverse mapping or brute force search. Reverse mapping is recommended.
    constexpr bool Erase(EntityID entityID) { return EraseBase(entityID); }

    // Erase id, aided with the original geometry. Reverse mapping is not used in this function, consider its usage, with the alternative Erase().
    constexpr bool Erase(EntityID entityID, EA::Geometry const& entityGeometry) { return EraseBase(entityID, entityGeometry); }

  public: // Search functions
    bool Contains(EA::Geometry const& geometry, EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE) const noexcept
    {
      for (auto nodeIt = GetNodeIt(geometry); nodeIt != m_nodes.end(); nodeIt = GetParentIt(nodeIt->first))
      {
        auto const& nodeEntityIDs = GetNodeEntities(&*nodeIt);
        bool const found = std::any_of(nodeEntityIDs.begin(), nodeEntityIDs.end(), [&](auto const& entityID) {
          if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
          {
            return GA::ArePointsEqual(geometry, EA::GetGeometry(entities, entityID), tolerance);
          }
          else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
          {
            return GA::AreBoxesEqual(geometry, EA::GetGeometry(entities, entityID), tolerance);
          }
          else
          {
            static_assert(false, "Unsupported geometry type!");
          }
          ORTHOTREE_UNREACHABLE();
        });
        if (found)
          return true;
      }

      return false;
    }

    bool Contains(EntityID const& entityID, EntityContainerView entities, TFloatScalar tolerance = GA::BASE_TOLERANCE) const noexcept
    {
      if constexpr (CONFIG::USE_REVERSE_MAPPING)
      {
        auto const pNodeID = detail::get_if(m_reverseMap, entityID);
        return pNodeID != nullptr && *pNodeID != GetNoneNodeID();
      }
      else
      {
        if (entities.size() == 0)
          return false;

        auto const& entityGeometry = EA::GetGeometry(entities, entityID);
        return Contains(entityGeometry, entities, tolerance);
      }
    }
  };
} // namespace OrthoTree
