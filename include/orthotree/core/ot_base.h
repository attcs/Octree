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

#include "../adapters/general.h"
#include "../detail/common.h"
#include "../detail/si_morton.h"
#include "configuration.h"

#include <climits>
#include <cstddef>
#include <limits>
#include <type_traits>
#include <variant>
#include <vector>


namespace OrthoTree
{

  template<typename TEntityAdapter, typename TGeometryAdapter, typename TConfiguration>
  class OrthoTreeCoreBase
  {
  protected:
    using EA = TEntityAdapter;
    using GA = TGeometryAdapter;
    using CONFIG = TConfiguration;
    using FloatGA = FloatGeometryAdapterOf<GA>;
    using SI = detail::MortonSpaceIndexing<GA::DIMENSION_NO, CONFIG::MAX_ALLOWED_DEPTH_ID>;

    using TScalar = typename GA::Scalar;
    using TFloatScalar = typename GA::FloatScalar;
    using TVector = typename GA::Vector;
    using TBox = typename GA::Box;
    using TRay = typename GA::Ray;
    using TPlane = typename GA::Plane;

    using NodeVector = typename FloatGA::Vector;
    using NodeBox = typename FloatGA::Box;

    using TreeBox = detail::BoundingBoxMinPointAndSize<NodeVector>;
    using NodeMinPointAndSize = detail::BoundingBoxMinPointAndSize<NodeVector>;

    using NodeGeometry = std::conditional_t<
      CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint,
      NodeVector,
      std::conditional_t<CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR, NodeMinPointAndSize, std::monostate>>;

  private:
    static_assert(CONFIG::MAX_ALLOWED_DEPTH_ID <= MAX_DEPTH_ID, "MAX_ALLOWED_DEPTH_ID of Configuration is too large.");
    static_assert(CONFIG::LOOSE_FACTOR >= 1.0 && CONFIG::LOOSE_FACTOR <= 2.0, "Wrong loose factor for Loose trees.");

  private:
    std::size_t m_maxElementNum = CONFIG::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES;
    depth_t m_maxDepthID = INVALID_DEPTH;

  private: // Serialization
    static constexpr uint32_t SERIALIZED_VERSION_ID = 0;

    template<typename TArchive, typename TEntityAdapter_, typename TGeometryAdapter_, typename TConfiguration_>
    friend void serialize(TArchive& ar, OrthoTreeCoreBase<TEntityAdapter_, TGeometryAdapter_, TConfiguration_>& core);

    std::conditional_t<CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None || CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR, TreeBox, std::monostate>
      m_nominalTreeBox;
    std::conditional_t<CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None && CONFIG::ALLOW_OUT_OF_SPACE_INSERTION, TreeBox, std::monostate> m_realTreeBox;
    std::conditional_t<CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint, std::vector<NodeVector>, std::monostate> m_nodeSize;

  public:
    using EntityContainerView = EA::EntityContainerView;
    using EntityID = EA::EntityID;
    using Entity = EA::Entity;
    using EntityGeometry = EA::Geometry;
    using ChildID = SI::ChildID;

  protected:
    constexpr OrthoTreeCoreBase() = default;

  protected:
    constexpr void InitBase(NodeVector const& treeMinPoint, NodeVector const& treeSize, depth_t maxDepthID, std::size_t maxElementNo) noexcept
    {
      ORTHOTREE_CRASH_IF(maxDepthID < 1, "maxDepthID must be larger than 0!");
      ORTHOTREE_CRASH_IF(
        maxDepthID > std::min(CONFIG::MAX_ALLOWED_DEPTH_ID, SI::MAX_THEORETICAL_DEPTH_ID),
        "maxDepthID is larger than the applicable with the current GA::DIMENSION_NO and Configuration::MAX_ALLOWED_DEPTH_ID!");
      ORTHOTREE_CRASH_IF(maxDepthID >= std::numeric_limits<uint8_t>::max(), "maxDepthID is too large.");
      ORTHOTREE_CRASH_IF(maxElementNo == 0, "maxElementNo must be larger than 0. It is allowed max entity number for one node.");
      ORTHOTREE_CRASH_IF(CHAR_BIT * sizeof(GridID) < maxDepthID, "GridID and maxDepthID are not compatible.");

      m_maxDepthID = maxDepthID;
      m_maxElementNum = maxElementNo;

      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
      {
        m_nominalTreeBox = TreeBox{ .minPoint = treeMinPoint, .size = treeSize };
        if constexpr (CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
        {
          m_realTreeBox = TreeBox{ .minPoint = treeMinPoint, .size = treeSize };
        }
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
      {
        // the 0-based depth size of the tree is m_maxDepthID+1, and a fictive childnode halfsize (+1) could be asked prematurely.
        depth_t constexpr additionalDepth = 2;
        auto const examinedDepthSize = m_maxDepthID + additionalDepth;

        auto constexpr multiplier = TFloatScalar(0.5);
        auto looseFactor = TFloatScalar(CONFIG::LOOSE_FACTOR);

        m_nodeSize.assign(examinedDepthSize, FloatGA::MakePoint());
        for (depth_t depthID = 0; depthID < examinedDepthSize; ++depthID, looseFactor *= multiplier)
          detail::static_for<GA::DIMENSION_NO>([&](auto dimensionID) noexcept {
            FloatGA::SetPointC(m_nodeSize[depthID], dimensionID, FloatGA::GetPointC(treeSize, dimensionID) * looseFactor);
          });
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        m_nominalTreeBox = TreeBox{ .minPoint = treeMinPoint, .size = treeSize };
      }
      else
      {
        static_assert(false);
      }
    }

    constexpr NodeBox GetNodeBox(depth_t depthID, auto const& nodeGeometry) const noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        return FloatGA::MakeBox(nodeGeometry.minPoint, FloatGA::Add(nodeGeometry.minPoint, nodeGeometry.size));
      }
      else
      {
        auto const& size = GetNodeSize(depthID);
        return FloatGA::MakeBox(nodeGeometry, FloatGA::Add(nodeGeometry, size));
      }
    }

    static constexpr NodeBox ComputeBoundingBox(EntityContainerView entities) noexcept
    {
      auto ext = FloatGA::MakeBoxInverted();
      for (auto const& entity : entities)
        detail::UniteInBox<FloatGA, GA>(ext, EA::GetGeometry(entity));
      return ext;
    }

  public:
    constexpr depth_t GetExaminationLevelID(depth_t depthID) const noexcept { return m_maxDepthID - depthID; }


    constexpr NodeVector CalculateNodeSize(depth_t depthID) const noexcept
      requires(CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
    {
      return FloatGA::Multiply(m_nominalTreeBox.size, TFloatScalar(CONFIG::LOOSE_FACTOR) / static_cast<TFloatScalar>(detail::pow2(depthID)));
    }

  public:
    constexpr auto GetMaxDepthID() const noexcept { return m_maxDepthID; }
    constexpr auto GetMaxElementNum() const noexcept { return m_maxElementNum; }
    constexpr auto GetDepthNo() const noexcept { return m_maxDepthID + 1; }
    static constexpr bool AreChildNodesOverlapping() noexcept { return CONFIG::LOOSE_FACTOR > 1.0; }

  protected:
    constexpr decltype(auto) GetNodeSize(depth_t depthID) const noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
      {
        if constexpr (CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
        {
          if (depthID == 0)
            return NodeVector(m_realTreeBox.size);
        }
        return CalculateNodeSize(depthID);
      }
      else
      {
        return m_nodeSize[depthID];
      }
    }

    constexpr NodeVector const& GetTreeBoxNominalMinPoint() const noexcept
      requires(CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None || CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
    {
      return m_nominalTreeBox.minPoint;
    }

    constexpr NodeVector const& GetTreeBoxNominalSize() const noexcept
      requires(CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None || CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
    {
      return m_nominalTreeBox.size;
    }

    constexpr NodeVector const& GetTreeBoxRealMinPoint() const noexcept
      requires(CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None && CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
    {
      return m_realTreeBox.minPoint;
    }

    constexpr NodeVector const& GetTreeBoxRealSize() const noexcept
      requires(CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None && CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
    {
      return m_realTreeBox.size;
    }

    constexpr void SetRealTreeMinPoint(NodeVector const& minPoint) noexcept
      requires(CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None && CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
    {
      m_realTreeBox.minPoint = minPoint;
    }

    constexpr void SetRealTreeSize(NodeVector const& size) noexcept
      requires(CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None && CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
    {
      m_realTreeBox.size = size;
    }

    constexpr void SetTreeSize(NodeVector const& treeSize) noexcept
      requires(CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None)
      {
        m_realTreeBox.size = treeSize;
      }
      else if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MinPoint)
      {
        m_nodeSize[0] = treeSize;
      }
    }

    constexpr void MoveTreeBox(NodeVector const& moveF) noexcept
    {
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None || CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::MBR)
      {
        FloatGA::MovePoint(m_nominalTreeBox.minPoint, moveF);
      }
      if constexpr (CONFIG::NODE_GEOMETRY_STORAGE == NodeGeometryStorage::None && CONFIG::ALLOW_OUT_OF_SPACE_INSERTION)
      {
        FloatGA::MovePoint(m_realTreeBox.minPoint, moveF);
      }
    }
  };

#define ORTHOTREE_DEPENDENT_TYPES(Base)                         \
  using EA = Base::EA;                                          \
  using GA = Base::GA;                                          \
  using CONFIG = Base::CONFIG;                                  \
  using FloatGA = Base::FloatGA;                                \
  using NodeVector = Base::NodeVector;                          \
  using NodeBox = Base::NodeBox;                                \
                                                                \
  using TScalar = typename GA::Scalar;                          \
  using TFloatScalar = typename GA::FloatScalar;                \
  using TVector = typename GA::Vector;                          \
  using TBox = typename GA::Box;                                \
  using TRay = typename GA::Ray;                                \
  using TPlane = typename GA::Plane;                            \
                                                                \
  using EntityContainerView = typename EA::EntityContainerView; \
  using EntityID = typename EA::EntityID;                       \
  using Entity = typename EA::Entity;                           \
  using EntityGeometry = typename EA::Geometry;                 \
                                                                \
  using ChildID = Base::ChildID
} // namespace OrthoTree
