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
#include "../serialization/nvp.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cmath>
#include <type_traits>
#include <variant>


namespace OrthoTree::detail
{

  template<typename TGeometryAdapter>
  class GridSpaceIndexing
  {
  public:
    using GA = TGeometryAdapter;
    using FloatGA = FloatGeometryAdapterOf<GA>;
    using FloatScalar = typename FloatGA::FloatScalar;
    using FloatVector = typename FloatGA::Vector;
    using FloatBox = typename FloatGA::Box;

    static constexpr dim_t DIMENSION_NO = GA::DIMENSION_NO;

    template<typename T>
    using DimArray = std::array<T, DIMENSION_NO>;

    // Grid cell identification type
    using GridPosition = DimArray<GridID>;

    // Min-max grid ID pairs
    using GridRange = std::array<GridPosition, 2>;

  public:
    constexpr GridSpaceIndexing() = default;

    constexpr GridSpaceIndexing(depth_t maxDepthID, FloatBox const& boxSpace) noexcept
    : m_maxRasterResolution(detail::pow2<depth_t, GridID>(maxDepthID))
    , m_maxRasterID(m_maxRasterResolution - 1)
    , m_boxSpace(boxSpace)
    {
      if constexpr (std::is_same_v<FloatScalar, float>)
      {
        if (maxDepthID >= 16)
          m_rasterization = ForcedDoubleRasterizationFactors{};
        else
          m_rasterization = NativeRasterizationFactors{};
      }
      else
      {
        m_rasterization = NativeRasterizationFactors{};
      }

      std::visit(
        [&](auto& rasterization) {
          using RasterizationType = std::decay_t<decltype(rasterization)>;
          using RasterizationFloat = typename RasterizationType::Float;

          auto& [sizeInDimensions, rasterizerFactors, derasterizerFactors] = rasterization;

          auto const subDivisionNoFactor = RasterizationFloat(m_maxRasterResolution);
          for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          {
            auto const dimSize = FloatGA::GetBoxMaxC(m_boxSpace, dimensionID) - FloatGA::GetBoxMinC(m_boxSpace, dimensionID);
            FloatGA::SetPointC(m_sizeInDimensions, dimensionID, dimSize);
            sizeInDimensions[dimensionID] = RasterizationFloat(dimSize);

            derasterizerFactors[dimensionID] = sizeInDimensions[dimensionID] / subDivisionNoFactor;
            auto const isFlat = sizeInDimensions[dimensionID] == 0;
            rasterizerFactors[dimensionID] = isFlat ? RasterizationFloat(1) : (subDivisionNoFactor / sizeInDimensions[dimensionID]);
          }
        },
        m_rasterization);

      m_volumeOfOverallSpace = FloatGA::GetBoxVolume(m_boxSpace);
    }

    constexpr GridSpaceIndexing(depth_t maxDepthID, typename GA::Box const& boxSpace) noexcept
      requires(!std::is_same_v<FloatGA, GA>)
    : GridSpaceIndexing(maxDepthID, ConvertBox<FloatGA, GA>(boxSpace))
    {}

  private:
    static constexpr uint32_t SERIALIZED_VERSION_ID = 0;

    template<typename TArchive, typename TGA>
    friend void serialize(TArchive& ar, GridSpaceIndexing<TGA>& grid);

  public:
    constexpr FloatVector GetMinPoint() const noexcept { return FloatGA::GetBoxMinPoint(m_boxSpace); }

    constexpr FloatVector const& GetSize() const noexcept { return m_sizeInDimensions; }

    constexpr FloatScalar GetVolume() const noexcept { return m_volumeOfOverallSpace; }

    constexpr FloatBox const& GetBoxSpace() const noexcept { return m_boxSpace; }

    constexpr void Move(typename GA::Vector const& moveVector) noexcept
    {
      FloatGA::MoveBox(m_boxSpace, ConvertPoint<FloatGA, GA>(moveVector));
    }

    constexpr GridID GetResolution() const noexcept { return m_maxRasterResolution; }

    constexpr FloatVector CalculateGridCellCenter(DimArray<GridID>&& gridID, depth_t&& centerLevel) const noexcept
    {
      return std::visit(
        [&](auto& rasterization) {
          using RasterizationType = std::decay_t<decltype(rasterization)>;
          using RasterizationFloat = typename RasterizationType::Float;
          auto& [sizeInDimensions, rasterizerFactors, derasterizerFactors] = rasterization;

          auto const halfGrid = RasterizationFloat(detail::pow2(centerLevel)) * RasterizationFloat(0.5);

          FloatVector center = FloatGA::MakePoint();
          detail::static_for<GA::DIMENSION_NO>([&](auto dimensionID) {
            FloatGA::SetPointC(
              center,
              dimensionID,
              FloatScalar((RasterizationFloat(gridID[dimensionID]) + halfGrid) * derasterizerFactors[dimensionID]) +
                FloatGA::GetBoxMinC(m_boxSpace, dimensionID));
          });

          return center;
        },
        m_rasterization);
    }

    constexpr DimArray<GridID> GetPointGridID(GA::Vector const& point) const noexcept
    {
      return std::visit(
        [&](auto& rasterization) {
          using RasterizationType = std::decay_t<decltype(rasterization)>;
          using RasterizationFloat = typename RasterizationType::Float;

          auto& [sizeInDimensions, rasterizerFactors, derasterizerFactors] = rasterization;

          auto gridIDs = DimArray<GridID>{};
          for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          {
            auto pointComponent = FloatScalar(GA::GetPointC(point, dimensionID)) - FloatGA::GetBoxMinC(m_boxSpace, dimensionID);
            if (!(pointComponent >= -GA::BASE_TOLERANCE && pointComponent <= sizeInDimensions[dimensionID] + GA::BASE_TOLERANCE))
            {
              gridIDs[0] = INVALID_GRIDID;
              return gridIDs;
            }

            if (pointComponent <= 0)
              gridIDs[dimensionID] = 0;
            else
            {
              auto const rasterID = GridID(RasterizationFloat(pointComponent) * rasterizerFactors[dimensionID]);
              gridIDs[dimensionID] = std::min<GridID>(m_maxRasterID, rasterID);
            }
          }
          return gridIDs;
        },
        m_rasterization);
    }

    constexpr std::array<DimArray<GridID>, 2> GetBoxGridID(GA::Box const& box) const noexcept
    {
      return std::visit(
        [&](auto& rasterization) {
          using RasterizationType = std::decay_t<decltype(rasterization)>;
          using RasterizationFloat = typename RasterizationType::Float;

          auto constexpr zero = RasterizationFloat{};
          auto const maxRasterResolutionF = RasterizationFloat(m_maxRasterResolution);
          auto const maxRasterIDF = RasterizationFloat(m_maxRasterID);

          auto& [sizeInDimensions, rasterizerFactors, derasterizerFactors] = rasterization;

          std::array<DimArray<GridID>, 2> gridID;
          for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          {
            auto const boxMin = FloatScalar(GA::GetBoxMinC(box, dimensionID)) - FloatGA::GetBoxMinC(m_boxSpace, dimensionID);
            auto const boxMax = FloatScalar(GA::GetBoxMaxC(box, dimensionID)) - FloatGA::GetBoxMinC(m_boxSpace, dimensionID);

            if (!(boxMin >= -GA::BASE_TOLERANCE && boxMax <= FloatGA::GetPointC(m_sizeInDimensions, dimensionID) + GA::BASE_TOLERANCE))
            {
              gridID[0][0] = INVALID_GRIDID;
              return gridID;
            }

            assert(boxMin <= boxMax && "Wrong bounding box. Input error.");
            auto const minComponentRasterID = RasterizationFloat(boxMin) * rasterizerFactors[dimensionID];
            auto const maxComponentRasterID = RasterizationFloat(boxMax) * rasterizerFactors[dimensionID];

            gridID[0][dimensionID] = static_cast<GridID>(std::clamp(minComponentRasterID, zero, maxRasterIDF));
            gridID[1][dimensionID] = static_cast<GridID>(std::clamp(maxComponentRasterID, zero, maxRasterResolutionF));

            if ((gridID[0][dimensionID] != gridID[1][dimensionID] && std::floor(maxComponentRasterID) == maxComponentRasterID) || gridID[1][dimensionID] >= m_maxRasterResolution)
            {
              --gridID[1][dimensionID];
            }

            assert(gridID[0][dimensionID] < m_maxRasterResolution);
            assert(gridID[1][dimensionID] < m_maxRasterResolution);
          }
          return gridID;
        },
        m_rasterization);
    }

    template<double LOOSE_FACTOR>
    constexpr std::pair<GridPosition, depth_t> GetLooseBoxGridData(GA::Box const& box) const noexcept
    {
      auto const& boxF = ConvertBox<FloatGA, GA>(box);
      if (!FloatGA::DoesBoxContainBox(m_boxSpace, boxF, GA::BASE_TOLERANCE))
        return { GridPosition{ INVALID_GRIDID }, 0 };

      auto const boxCenter = FloatGA::GetBoxCenter(boxF);
      auto const boxSize = FloatGA::GetBoxSize(boxF);
      return std::visit(
        [&](auto& rasterization) -> std::pair<GridPosition, depth_t> {
          using RasterizationType = std::decay_t<decltype(rasterization)>;
          using RasterizationFloat = typename RasterizationType::Float;

          auto& [sizeInDimensions, rasterizerFactors, derasterizerFactors] = rasterization;

          GridPosition boxCenterGrid;
          static_for<DIMENSION_NO>([&](auto dimensionID) noexcept {
            auto const centerCoord =
              RasterizationFloat(FloatGA::GetPointC(boxCenter, dimensionID) - FloatGA::GetBoxMinC(m_boxSpace, dimensionID)) *
              rasterizerFactors[dimensionID];
            boxCenterGrid[dimensionID] = static_cast<GridID>(std::clamp(centerCoord, RasterizationFloat(0), RasterizationFloat(m_maxRasterID)));
          });

          auto maxRelativeSize = RasterizationFloat{};
          static_for<DIMENSION_NO>([&](auto dimensionID) noexcept {
            maxRelativeSize = std::max(maxRelativeSize, RasterizationFloat(FloatGA::GetPointC(boxSize, dimensionID)) * rasterizerFactors[dimensionID]);
          });

          GridID maxRelativeGridSize = GridID(std::ceil(maxRelativeSize));
          if (maxRelativeGridSize == 0)
            return { boxCenterGrid, 0 };

          depth_t const maxDepthID = static_cast<depth_t>(std::countr_zero(m_maxRasterResolution));
          depth_t levelID = std::min<depth_t>(maxDepthID, static_cast<depth_t>(std::bit_width(maxRelativeGridSize - 1)));
          assert(levelID <= maxDepthID);

          // depth calculation
          if constexpr (LOOSE_FACTOR != 2.0)
          {
            while (levelID < maxDepthID)
            {
              auto const cellGridSize = GridID(1) << levelID;
              bool isContained = true;
              static_for<DIMENSION_NO>([&](auto dimensionID) noexcept {
                if (!isContained)
                  return;

                auto const cellGridMin = (boxCenterGrid[dimensionID] / cellGridSize) * cellGridSize;

                auto const cellGridCenter = RasterizationFloat(cellGridMin) + RasterizationFloat(cellGridSize) * RasterizationFloat(0.5);
                auto const cellCenterWorld =
                  RasterizationFloat(FloatGA::GetBoxMinC(m_boxSpace, dimensionID)) + cellGridCenter * derasterizerFactors[dimensionID];
                auto const halfLooseCellSizeWorld =
                  RasterizationFloat(cellGridSize) * RasterizationFloat(LOOSE_FACTOR * 0.5) * derasterizerFactors[dimensionID];

                auto const looseMin = FloatScalar(cellCenterWorld - halfLooseCellSizeWorld);
                auto const looseMax = FloatScalar(cellCenterWorld + halfLooseCellSizeWorld);
                if (!FloatGA::DoesBoxContainBox(
                      looseMin,
                      looseMax,
                      static_cast<FloatScalar>(FloatGA::GetBoxMinC(boxF, dimensionID)),
                      static_cast<FloatScalar>(FloatGA::GetBoxMaxC(boxF, dimensionID)),
                      GA::BASE_TOLERANCE))
                {
                  isContained = false;
                }
              });

              if (isContained)
                break;

              ++levelID;
            }
          }

          return { boxCenterGrid, levelID };
        },
        m_rasterization);
    }

  private:
    struct NativeRasterizationFactors
    {
      using Float = FloatScalar;

      std::array<FloatScalar, GA::DIMENSION_NO> sizeInDimensions = {};
      std::array<FloatScalar, GA::DIMENSION_NO> rasterizerFactors = {};
      std::array<FloatScalar, GA::DIMENSION_NO> derasterizerFactors = {};

      template<typename TArchive>
      void serialize(TArchive& ar)
      {
        ar& ORTHOTREE_NVP_INT(sizeInDimensions);
        ar& ORTHOTREE_NVP_INT(rasterizerFactors);
        ar& ORTHOTREE_NVP_INT(derasterizerFactors);
      }
    };

    // float32_t with large maxDepthID would lead to precision issues, increase double precision is required.
    struct ForcedDoubleRasterizationFactors
    {
      using Float = double;

      std::array<double, GA::DIMENSION_NO> sizeInDimensions = {};
      std::array<double, GA::DIMENSION_NO> rasterizerFactors = {};
      std::array<double, GA::DIMENSION_NO> derasterizerFactors = {};

      template<typename TArchive>
      void serialize(TArchive& ar)
      {
        ar& ORTHOTREE_NVP_INT(sizeInDimensions);
        ar& ORTHOTREE_NVP_INT(rasterizerFactors);
        ar& ORTHOTREE_NVP_INT(derasterizerFactors);
      }
    };

  private:
    GridID m_maxRasterResolution = {};
    GridID m_maxRasterID = {};

    FloatScalar m_volumeOfOverallSpace = {};
    FloatBox m_boxSpace = FloatGA::MakeBox();
    FloatVector m_sizeInDimensions = FloatGA::MakePoint();

    std::variant<NativeRasterizationFactors, ForcedDoubleRasterizationFactors> m_rasterization = {};
  };
} // namespace OrthoTree::detail
