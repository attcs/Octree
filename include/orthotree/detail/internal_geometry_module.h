/*
MIT License

Copyright (c) 2021 Attila Csik�s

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

#include "../adapters/concepts.h"
#include "../core/types.h"
#include "../serialization/nvp.h"
#include "common.h"
#include "utils.h"

#include <algorithm>
#include <array>
#include <bitset>
#include <cassert>
#include <cmath>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <limits>
#include <optional>
#include <type_traits>
#include <utility>


namespace OrthoTree::detail
{

  // Internal geometry system which
  //  - can be instantiated
  //  - is float-based (and not suffer from integer arithmetic issues)
  template<typename TGeometryAdapter>
  struct InternalGeometryModule
  {
    using GA = TGeometryAdapter;

    using TScalar = typename GA::Scalar;
    using TFloatScalar = typename GA::FloatScalar;
    using TVector = typename GA::Vector;
    using TBox = typename GA::Box;
    using TRay = typename GA::Ray;
    using TPlane = typename GA::Plane;

    static constexpr dim_t DIMENSION_NO = GA::DIMENSION_NO;

    using Geometry = GA::FloatScalar;
    using Vector = std::array<Geometry, DIMENSION_NO>;

    struct Box
    {
      Vector Min, Max;

      template<typename TArchive>
      void serialize(TArchive& ar)
      {
        ar& ORTHOTREE_NVP_INT(Min);
        ar& ORTHOTREE_NVP_INT(Max);
      }
    };

    static constexpr Geometry Size2(Vector const& vector) noexcept
    {
      auto d2 = Geometry{ 0 };
      ORTHOTREE_LOOPIVDEP
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        d2 += vector[dimensionID] * vector[dimensionID];

      return d2;
    }

    static Geometry Size(Vector const& vector) noexcept { return std::sqrt(Size2(vector)); }

    static constexpr Vector GetBoxCenter(Box const& box) noexcept
    {
      Vector center;
      static_for<DIMENSION_NO>([&](auto dimensionID) { center[dimensionID] = (box.Min[dimensionID] + box.Max[dimensionID]) * Geometry(0.5); });
      return center;
    }

    static constexpr Vector Multiply(Vector const& v, Geometry scalar) noexcept
    {
      Vector result;
      static_for<DIMENSION_NO>([&](auto dimensionID) { result[dimensionID] = v[dimensionID] * scalar; });
      return result;
    }

    static constexpr Vector Sub(Vector const& v1, Vector const& v2) noexcept
    {
      Vector v;
      static_for<DIMENSION_NO>([&](auto dimensionID) { v[dimensionID] = v1[dimensionID] - v2[dimensionID]; });
      return v;
    }

    static constexpr Vector Add(Vector const& v1, Vector const& v2) noexcept
    {
      Vector v;
      static_for<DIMENSION_NO>([&](auto dimensionID) { v[dimensionID] = v1[dimensionID] + v2[dimensionID]; });
      return v;
    }

    static constexpr Vector GetBoxMinPointAD(TBox const& box) noexcept
    {
      Vector minPoint;
      static_for<DIMENSION_NO>([&](auto dimensionID) { minPoint[dimensionID] = Geometry(GA::GetBoxMinC(box, dimensionID)); });
      return minPoint;
    }

    static constexpr Vector GetBoxCenterAD(TBox const& box) noexcept
    {
      Vector center;
      static_for<DIMENSION_NO>(
        [&](auto dimensionID) { center[dimensionID] = (GA::GetBoxMinC(box, dimensionID) + GA::GetBoxMaxC(box, dimensionID)) * Geometry(0.5); });
      return center;
    }

    static constexpr Vector GetBoxSizeAD(TBox const& box) noexcept
    {
      Vector sizes;
      static_for<DIMENSION_NO>(
        [&](auto dimensionID) { sizes[dimensionID] = Geometry((GA::GetBoxMaxC(box, dimensionID) - GA::GetBoxMinC(box, dimensionID))); });
      return sizes;
    }

    static constexpr bool AreBoxesOverlappingStrict(Box const& a, Box const& b) noexcept
    {
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        if (!(a.Min[dimensionID] < b.Max[dimensionID]) || !(b.Min[dimensionID] < a.Max[dimensionID]))
          return false;
      }

      return true;
    }

    static constexpr bool AreBoxesOverlappingStrictAD(TBox const& a, Box const& b) noexcept
    {
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        if (!(Geometry(GA::GetBoxMinC(a, dimensionID)) < b.Max[dimensionID]) || !(b.Min[dimensionID] < Geometry(GA::GetBoxMaxC(a, dimensionID))))
          return false;
      }

      return true;
    }

    static constexpr bool AreBoxesOverlappingWithTolerance(Box const& a, Box const& b, Geometry tolerance) noexcept
    {
      if (tolerance >= Geometry(0))
        return AreBoxesOverlappingStrict(a, b);
      if (detail::isnan(tolerance))
        return false;

      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        if (!(a.Min[dimensionID] <= a.Max[dimensionID]) || !(b.Min[dimensionID] <= b.Max[dimensionID]))
          return false;
        if (!(a.Min[dimensionID] + tolerance < b.Max[dimensionID]) || !(b.Min[dimensionID] + tolerance < a.Max[dimensionID]))
          return false;
      }

      return true;
    }

    static constexpr bool AreBoxesOverlappingWithToleranceAD(TBox const& a, Box const& b, Geometry tolerance) noexcept
    {
      if (tolerance >= Geometry(0))
        return AreBoxesOverlappingStrictAD(a, b);
      if (detail::isnan(tolerance))
        return false;

      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const aMin = Geometry(GA::GetBoxMinC(a, dimensionID));
        auto const aMax = Geometry(GA::GetBoxMaxC(a, dimensionID));
        if (!(aMin <= aMax) || !(b.Min[dimensionID] <= b.Max[dimensionID]))
          return false;
        if (!(aMin + tolerance < b.Max[dimensionID]) || !(b.Min[dimensionID] + tolerance < aMax))
          return false;
      }

      return true;
    }

    static constexpr bool AreBoxesWithinDistance(Box const& a, Box const& b, Geometry maxDistance) noexcept
    {
      if (detail::isnan(maxDistance))
        return false;

      auto const tol = maxDistance > Geometry(0) ? maxDistance : Geometry(0);
      auto const tol2 = tol * tol;
      Geometry dist2 = {};
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        if (!(a.Min[dimensionID] <= a.Max[dimensionID]) || !(b.Min[dimensionID] <= b.Max[dimensionID]))
          return false;

        auto const gap = std::max(a.Min[dimensionID] - b.Max[dimensionID], b.Min[dimensionID] - a.Max[dimensionID]);
        if (gap > Geometry(0))
        {
          if (gap > tol)
            return false;
          dist2 += gap * gap;
        }
      }

      return dist2 <= tol2;
    }

    static constexpr bool IsPointWithinBoxDistanceAD(TVector const& point, Box const& box, Geometry maxDistance) noexcept
    {
      if (detail::isnan(maxDistance))
        return false;

      auto const tol = maxDistance > Geometry(0) ? maxDistance : Geometry(0);
      auto const tol2 = tol * tol;
      Geometry dist2 = {};
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        if (!(box.Min[dimensionID] <= box.Max[dimensionID]))
          return false;

        auto const p = Geometry(GA::GetPointC(point, dimensionID));
        if (detail::isnan(p))
          return false;

        auto const gap = std::max(box.Min[dimensionID] - p, p - box.Max[dimensionID]);
        if (gap > Geometry(0))
        {
          if (gap > tol)
            return false;
          dist2 += gap * gap;
        }
      }

      return dist2 <= tol2;
    }

    // Conservative rounding slack for boxes reconstructed from {minPoint, size} or nominal grid boundaries
    static constexpr Box InflateBoxForRounding(Box box) noexcept
    {
      constexpr auto relSlack = std::numeric_limits<Geometry>::epsilon() * Geometry(4);
      constexpr auto absSlack = static_cast<Geometry>(GA::BASE_TOLERANCE);
      constexpr auto maxVal = std::numeric_limits<Geometry>::max();
      auto const absC = [](Geometry v) noexcept { return v < Geometry(0) ? -v : v; };

      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        if (!(box.Min[dimensionID] <= box.Max[dimensionID]) || box.Min[dimensionID] == maxVal)
          return box;

        auto const mag = std::max(absC(box.Min[dimensionID]), absC(box.Max[dimensionID]));
        auto const slack = std::max(absSlack, mag * relSlack);
        if (detail::isfinite(slack))
        {
          box.Min[dimensionID] -= slack;
          box.Max[dimensionID] += slack;
        }
      }

      return box;
    }

    template<GeometryType GEOMETRY_TYPE>
    static constexpr bool AreNodeBoxesOverlappingForCollision(Box const& a, Box const& b, Geometry tolerance) noexcept
    {
      if constexpr (GEOMETRY_TYPE == GeometryType::Point)
        return AreBoxesWithinDistance(a, b, tolerance);
      else if constexpr (GEOMETRY_TYPE == GeometryType::Box)
        return AreBoxesOverlappingWithTolerance(a, b, tolerance);
      else
        static_assert(false, "Unsupported geometry type!");
    }

    template<typename TEntityGeometry>
    static constexpr bool DoesEntityOverlapBoxForCollisionAD(TEntityGeometry const& geom, Box const& box, Geometry tolerance) noexcept
    {
      using EntityGeometry = std::remove_cvref_t<TEntityGeometry>;
      if constexpr (std::is_same_v<TVector, EntityGeometry>)
        return IsPointWithinBoxDistanceAD(geom, box, tolerance);
      else if constexpr (std::is_same_v<TBox, EntityGeometry>)
        return AreBoxesOverlappingWithToleranceAD(geom, box, tolerance);
      else
        static_assert(false, "Unsupported geometry type!");
    }

    template<typename TEntityGeometry>
    static constexpr bool AreEntitiesCollidingAD(TEntityGeometry const& a, TEntityGeometry const& b, Geometry tolerance) noexcept
    {
      using EntityGeometry = std::remove_cvref_t<TEntityGeometry>;
      if constexpr (std::is_same_v<TVector, EntityGeometry>)
      {
        if (detail::isnan(tolerance))
          return false;
        return GA::ArePointsEqual(a, b, tolerance > Geometry(0) ? tolerance : Geometry(0));
      }
      else if constexpr (std::is_same_v<TBox, EntityGeometry>)
      {
        return GA::AreBoxesOverlappedStrict(a, b, tolerance);
      }
      else
      {
        static_assert(false, "Unsupported geometry type!");
      }
    }

    template<typename TEntityGeometry>
    static constexpr Geometry GetEntityCenterCAD(TEntityGeometry const& entityGeometry, dim_t dimensionID) noexcept
    {
      using EntityGeometry = std::remove_cvref_t<TEntityGeometry>;
      if constexpr (std::is_same_v<TVector, EntityGeometry>)
        return Geometry(GA::GetPointC(entityGeometry, dimensionID));
      else if constexpr (std::is_same_v<TBox, EntityGeometry>)
        return Geometry(GA::GetBoxMinC(entityGeometry, dimensionID)) * Geometry(0.5) +
               Geometry(GA::GetBoxMaxC(entityGeometry, dimensionID)) * Geometry(0.5);
      else
        static_assert(false, "Unsupported geometry type!");
    }

    static bool AreBoxesOverlappingByMinPoint(
      Vector const& minPointLhs, Vector const& sizeLhs, Vector const& minPointRhs, Vector const& sizeRhs, Geometry tolerance) noexcept
    {
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const maxLhs = minPointLhs[dimensionID] + sizeLhs[dimensionID];
        auto const maxRhs = minPointRhs[dimensionID] + sizeRhs[dimensionID];

        if (maxLhs <= minPointRhs[dimensionID] - tolerance || maxRhs <= minPointLhs[dimensionID] - tolerance)
          return false;
      }

      return true;
    }

    static constexpr void MoveAD(Vector& v, TVector const& moveVector) noexcept
    {
      ORTHOTREE_LOOPIVDEP
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        v[dimensionID] += GA::GetPointC(moveVector, dimensionID);
    }

    static constexpr void MoveAD(Box& box, TVector const& moveVector) noexcept
    {
      ORTHOTREE_LOOPIVDEP
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        box.Min[dimensionID] += GA::GetPointC(moveVector, dimensionID);
        box.Max[dimensionID] += GA::GetPointC(moveVector, dimensionID);
      }
    }

    static constexpr TScalar DotAD(TVector const& ptL, Vector const& ptR) noexcept
    {
      auto value = TScalar{};
      ORTHOTREE_LOOPIVDEP
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        value += GA::GetPointC(ptL, dimensionID) * ptR[dimensionID];

      return value;
    }

    static constexpr bool DoesRangeContainBox(Geometry rangeMin, Geometry rangeMax, Geometry boxMin, Geometry boxMax, Geometry tolerance) noexcept
    {
      if (rangeMin - tolerance > boxMin || boxMin > rangeMax + tolerance)
        return false;

      if (rangeMin - tolerance > boxMax || boxMax > rangeMax + tolerance)
        return false;

      return true;
    }

    static constexpr bool DoesRangeContainBoxAD(TBox const& range, Box const& box, GA::FloatScalar tolerance) noexcept
    {
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        if (!DoesRangeContainBox(
              Geometry(GA::GetBoxMinC(range, dimensionID)), Geometry(GA::GetBoxMaxC(range, dimensionID)), box.Min[dimensionID], box.Max[dimensionID], tolerance))
        {
          return false;
        }
      }
      return true;
    }

    static constexpr bool DoesRangeContainBoxAD(Box const& range, TBox const& box, GA::FloatScalar tolerance) noexcept
    {
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        if (!DoesRangeContainBox(
              range.Min[dimensionID], range.Max[dimensionID], Geometry(GA::GetBoxMinC(box, dimensionID)), Geometry(GA::GetBoxMaxC(box, dimensionID)), tolerance))
        {
          return false;
        }
      }
      return true;
    }

    static constexpr bool DoesRangeContainBoxAD(Box const& range, Box const& box, GA::FloatScalar tolerance) noexcept
    {
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        if (!DoesRangeContainBox(range.Min[dimensionID], range.Max[dimensionID], box.Min[dimensionID], box.Max[dimensionID], tolerance))
        {
          return false;
        }
      }
      return true;
    }

    static constexpr bool DoesRangeContainBoxAD(TBox const& range, Vector const& minPoint, Vector const& size, GA::FloatScalar tolerance) noexcept
    {
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        const auto boxMax = minPoint[dimensionID] + size[dimensionID];

        if (!DoesRangeContainBox(
              Geometry(GA::GetBoxMinC(range, dimensionID)), Geometry(GA::GetBoxMaxC(range, dimensionID)), minPoint[dimensionID], boxMax, tolerance))
        {
          return false;
        }
      }
      return true;
    }

    static constexpr PlaneRelation GetBoxPlaneRelationAD(
      Vector const& minPoint, Vector const& size, TScalar distanceOfOrigo, TVector const& planeNormal, TFloatScalar tolerance) noexcept
    {
      assert(GA::IsNormalizedVector(planeNormal));

      Vector center;
      Vector halfSize;
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        halfSize[dimensionID] = size[dimensionID] * Geometry(0.5);
        center[dimensionID] = minPoint[dimensionID] + halfSize[dimensionID];
      }

      auto radiusProjected = double(tolerance);
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        radiusProjected += halfSize[dimensionID] * std::abs(GA::GetPointC(planeNormal, dimensionID));

      auto const centerProjected = DotAD(planeNormal, center) - distanceOfOrigo;

      if (centerProjected + radiusProjected < 0.0)
        return PlaneRelation::Negative;

      if (centerProjected - radiusProjected > 0.0)
        return PlaneRelation::Positive;

      return PlaneRelation::Hit;
    }

    static consteval Box BoxInvertedInit() noexcept
    {
      Box ext;
      ext.Min.fill(+std::numeric_limits<Geometry>::max());
      ext.Max.fill(-std::numeric_limits<Geometry>::max());
      return ext;
    }

    static constexpr Box GetBoxAD(TBox const& box) noexcept
    {
      Box boxIGM;
      detail::static_for<DIMENSION_NO>([&](auto dimensionID) {
        boxIGM.Min[dimensionID] = Geometry(GA::GetBoxMinC(box, dimensionID));
        boxIGM.Max[dimensionID] = Geometry(GA::GetBoxMaxC(box, dimensionID));
      });

      return boxIGM;
    }

    static constexpr Box GetBoxAD(TVector const& point) noexcept
    {
      Box boxIGM;
      detail::static_for<DIMENSION_NO>([&](auto dimensionID) {
        auto const pointValue = Geometry(GA::GetPointC(point, dimensionID));
        boxIGM.Min[dimensionID] = pointValue;
        boxIGM.Max[dimensionID] = pointValue;
      });

      return boxIGM;
    }

    template<typename TEntityGeometry>
    static constexpr void UniteInBoxAD(Box& box, TEntityGeometry const& entityGeometry) noexcept
    {
      using EntityGeometry = std::remove_cv_t<TEntityGeometry>;

      detail::static_for<DIMENSION_NO>([&](auto dimensionID) {
        if constexpr (std::is_same_v<TVector, EntityGeometry>)
        {
          auto const point = Geometry(GA::GetPointC(entityGeometry, dimensionID));
          box.Min[dimensionID] = std::min(box.Min[dimensionID], point);
          box.Max[dimensionID] = std::max(box.Max[dimensionID], point);
        }
        else if constexpr (std::is_same_v<TBox, EntityGeometry>)
        {
          box.Min[dimensionID] = std::min(box.Min[dimensionID], Geometry(GA::GetBoxMinC(entityGeometry, dimensionID)));
          box.Max[dimensionID] = std::max(box.Max[dimensionID], Geometry(GA::GetBoxMaxC(entityGeometry, dimensionID)));
        }
        else if constexpr (std::is_same_v<Box, EntityGeometry>)
        {
          box.Min[dimensionID] = std::min(box.Min[dimensionID], entityGeometry.Min[dimensionID]);
          box.Max[dimensionID] = std::max(box.Max[dimensionID], entityGeometry.Max[dimensionID]);
        }
        else
        {
          static_assert(false);
        }
      });
    }

    template<typename EA>
    static constexpr Box GetBoundingBoxAD(typename EA::EntityContainerView entities) noexcept
    {
      auto ext = BoxInvertedInit();
      for (auto const& entity : entities)
      {
        auto const& entityGeometry = EA::GetGeometry(entity);
        if constexpr (EA::GEOMETRY_TYPE == GeometryType::Point)
        {
          detail::static_for<GA::DIMENSION_NO>([&](auto dimensionID) {
            auto const pointValue = Geometry(GA::GetPointC(entityGeometry, dimensionID));
            ext.Min[dimensionID] = std::min(ext.Min[dimensionID], pointValue);
            ext.Max[dimensionID] = std::max(ext.Max[dimensionID], pointValue);
          });
        }
        else if constexpr (EA::GEOMETRY_TYPE == GeometryType::Box)
        {
          detail::static_for<GA::DIMENSION_NO>([&](auto dimensionID) {
            ext.Min[dimensionID] = std::min(ext.Min[dimensionID], Geometry(GA::GetBoxMinC(entityGeometry, dimensionID)));
            ext.Max[dimensionID] = std::max(ext.Max[dimensionID], Geometry(GA::GetBoxMaxC(entityGeometry, dimensionID)));
          });
        }
        else
        {
          static_assert(false);
        }
      }
      return ext;
    }

    static constexpr bool DoesBoxContainPointAD(Box const& box, TVector const& point, TFloatScalar tolerance = GA::Tolerance) noexcept
    {
      if (tolerance != 0.0)
      {
        assert(tolerance > 0);
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        {
          auto const pointValue = Geometry(GA::GetPointC(point, dimensionID));

          if (!(box.Min[dimensionID] - tolerance < pointValue && pointValue < box.Max[dimensionID] + tolerance))
            return false;
        }
      }
      else
      {
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        {
          auto const pointValue = Geometry(GA::GetPointC(point, dimensionID));

          if (!(box.Min[dimensionID] <= pointValue && pointValue <= box.Max[dimensionID]))
            return false;
        }
      }
      return true;
    }

    static constexpr bool DoesBoxContainPointAD(Vector const& minPoint, Vector const& size, TVector const& point, TFloatScalar tolerance = GA::Tolerance) noexcept
    {
      if (tolerance != 0.0)
      {
        assert(tolerance > 0);
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        {
          auto const halfSize = size[dimensionID] * Geometry(0.5);
          auto const pointDistance = std::abs(Geometry(GA::GetPointC(point, dimensionID)) - minPoint[dimensionID] - halfSize);
          if (pointDistance >= halfSize + tolerance)
            return false;
        }
      }
      else
      {
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        {
          auto const halfSize = size[dimensionID] * Geometry(0.5);
          auto const pointDistance = std::abs(Geometry(GA::GetPointC(point, dimensionID)) - minPoint[dimensionID] - halfSize);
          if (pointDistance > halfSize)
            return false;
        }
      }
      return true;
    }

    static Geometry GetBoxWallDistanceAD(TVector const& searchPoint, Vector const& minPoint, Vector const& size, bool isInsideConsideredAsZero) noexcept
    {
      Vector centerDistance;
      Vector halfSize;
      bool isInside = true;
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        halfSize[dimensionID] = size[dimensionID] * Geometry(0.5);
        centerDistance[dimensionID] = std::abs(minPoint[dimensionID] + halfSize[dimensionID] - Geometry(GA::GetPointC(searchPoint, dimensionID)));
        isInside &= centerDistance[dimensionID] <= halfSize[dimensionID];
      }

      if (isInside)
      {
        if (isInsideConsideredAsZero)
          return Geometry{};

        auto minWallDistance = halfSize[0];
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        {
          auto const wallDistance = halfSize[dimensionID] - centerDistance[dimensionID];
          minWallDistance = std::min(minWallDistance, wallDistance);
        }
        return minWallDistance;
      }
      else
      {
        Vector distance;
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        {
          distance[dimensionID] = std::max(Geometry{}, centerDistance[dimensionID] - halfSize[dimensionID]);
        }
        return Size(distance);
      }
    }

    static constexpr Geometry GetBoxExtentSum(Box const& box) noexcept
    {
      Geometry sum = {};
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        sum += box.Max[dimensionID] - box.Min[dimensionID];
      return sum;
    }

    static constexpr Geometry GetBoxSplitCostMetric(Box const& box, [[maybe_unused]] bool useLinearMetric = false) noexcept
    {
      if constexpr (DIMENSION_NO == 1)
      {
        return box.Max[0] - box.Min[0];
      }
      else if constexpr (DIMENSION_NO == 2)
      {
        return (box.Max[0] - box.Min[0]) + (box.Max[1] - box.Min[1]);
      }
      else if constexpr (DIMENSION_NO == 3)
      {
        auto const dx = box.Max[0] - box.Min[0];
        auto const dy = box.Max[1] - box.Min[1];
        auto const dz = box.Max[2] - box.Min[2];
        if (useLinearMetric)
          return dx + dy + dz;
        return dx * dy + dy * dz + dz * dx;
      }
      else
      {
        return GetBoxExtentSum(box);
      }
    }

    static constexpr Geometry GetVolumeAD(Box const& range) noexcept
    {
      Geometry volume = 1.0;
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        volume *= range.Max[dimensionID] - range.Min[dimensionID];
      }
      return volume;
    }

    static constexpr Geometry GetVolumeAD(TBox const& range) noexcept
    {
      Geometry volume = 1.0;
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        volume *= Geometry(GA::GetBoxMaxC(range, dimensionID) - GA::GetBoxMinC(range, dimensionID));
      }
      return volume;
    }

    static constexpr Geometry GetSurfaceAreaAD(Box const& range) noexcept
    {
      if constexpr (DIMENSION_NO == 2)
      {
        return ((range.Max[0] - range.Min[0]) + (range.Max[1] - range.Min[1])) * 2.0;
      }
      else if constexpr (DIMENSION_NO == 3)
      {
        auto const dx = range.Max[0] - range.Min[0];
        auto const dy = range.Max[1] - range.Min[1];
        auto const dz = range.Max[2] - range.Min[2];
        return (dx * dy + dy * dz + dz * dx) * 2.0;
      }
      else
      {
        Geometry surfaceArea = 0.0;
        static_for<DIMENSION_NO>([&](auto dimensionID) {
          Geometry faceArea = 1.0;
          static_for<DIMENSION_NO>([&](auto otherDimID) {
            if (otherDimID != dimensionID)
              faceArea *= (range.Max[otherDimID] - range.Min[otherDimID]);
          });
          surfaceArea += faceArea;
        });
        return surfaceArea * 2.0;
      }
    }

    static constexpr Geometry GetSurfaceAreaAD(TBox const& range) noexcept
    {
      if constexpr (DIMENSION_NO == 2)
      {
        return (Geometry(GA::GetBoxMaxC(range, 0) - GA::GetBoxMinC(range, 0)) + Geometry(GA::GetBoxMaxC(range, 1) - GA::GetBoxMinC(range, 1))) * 2.0;
      }
      else if constexpr (DIMENSION_NO == 3)
      {
        auto const dx = Geometry(GA::GetBoxMaxC(range, 0) - GA::GetBoxMinC(range, 0));
        auto const dy = Geometry(GA::GetBoxMaxC(range, 1) - GA::GetBoxMinC(range, 1));
        auto const dz = Geometry(GA::GetBoxMaxC(range, 2) - GA::GetBoxMinC(range, 2));
        return (dx * dy + dy * dz + dz * dx) * 2.0;
      }
      else
      {
        Geometry surfaceArea = 0.0;
        static_for<DIMENSION_NO>([&](auto dimensionID) {
          Geometry faceArea = 1.0;
          static_for<DIMENSION_NO>([&](auto otherDimID) {
            if (otherDimID != dimensionID)
              faceArea *= Geometry(GA::GetBoxMaxC(range, otherDimID) - GA::GetBoxMinC(range, otherDimID));
          });
          surfaceArea += faceArea;
        });
        return surfaceArea * 2.0;
      }
    }

    class RayHitTester
    {
    public:
      constexpr static std::optional<RayHitTester> Make(const TVector& origin, const TVector& normalizedDirection, Geometry minTolerance, Geometry toleranceIncrement)
      {
        if (!GA::IsNormalizedVector(normalizedDirection))
        {
          assert(false && "Normalized vector is required for Ray direction!");
          return std::nullopt;
        }

        auto boxPickTester = std::optional<RayHitTester>(std::in_place, RayHitTester{});
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          boxPickTester->m_origin[dimensionID] = GA::GetPointC(origin, dimensionID);

        boxPickTester->m_minTolerance = minTolerance;
        boxPickTester->m_toleranceIncrement = toleranceIncrement;

        detail::static_for<DIMENSION_NO>(
          [&](dim_t dimensionID) noexcept { boxPickTester->m_normalizedDirection[dimensionID] = GA::GetPointC(normalizedDirection, dimensionID); });

        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        {
          auto const nd = Geometry(GA::GetPointC(normalizedDirection, dimensionID));
          auto const isNanCompnent = std::fabs(nd) < 2.0 * std::numeric_limits<Geometry>::epsilon();
          boxPickTester->m_inverseDirection[dimensionID] = isNanCompnent ? std::numeric_limits<Geometry>::quiet_NaN() : (Geometry(1) / nd);
          boxPickTester->m_signInfo.set(dimensionID, nd < 0);
          boxPickTester->m_isZeroDirection.set(dimensionID, isNanCompnent);
          boxPickTester->m_hasNaNComponent |= isNanCompnent;
        }

        return boxPickTester;
      }

      struct PickResult
      {
        Geometry enterDistance, exitDistance;
      };

      template<bool isConeToleranceConsidered = true>
      constexpr std::optional<PickResult> Hit(const Vector& minPoint, const Vector& size) const noexcept
      {
        Vector minDifference, maxDifference;
        detail::static_for<DIMENSION_NO>(
          [&](dim_t dimensionID) noexcept { minDifference[dimensionID] = minPoint[dimensionID] - m_origin[dimensionID]; });
        detail::static_for<DIMENSION_NO>(
          [&](dim_t dimensionID) noexcept { maxDifference[dimensionID] = minPoint[dimensionID] + size[dimensionID] - m_origin[dimensionID]; });

        return BoxHitTest<isConeToleranceConsidered>(minDifference, maxDifference);
      }

      template<bool isConeToleranceConsidered = true>
      constexpr std::optional<PickResult> Hit(const TBox& box) const noexcept
      {
        Vector minDifference, maxDifference;
        detail::static_for<DIMENSION_NO>(
          [&](dim_t dimensionID) noexcept { minDifference[dimensionID] = GA::GetBoxMinC(box, dimensionID) - m_origin[dimensionID]; });
        detail::static_for<DIMENSION_NO>(
          [&](dim_t dimensionID) noexcept { maxDifference[dimensionID] = GA::GetBoxMaxC(box, dimensionID) - m_origin[dimensionID]; });

        return BoxHitTest<isConeToleranceConsidered>(minDifference, maxDifference);
      }

      template<bool isConeToleranceConsidered = true>
      constexpr std::optional<PickResult> Hit(const TVector& point) const noexcept
      {
        Vector v;
        detail::static_for<DIMENSION_NO>([&](dim_t d) noexcept { v[d] = GA::GetPointC(point, d) - m_origin[d]; });

        auto t = Geometry{};
        detail::static_for<DIMENSION_NO>([&](dim_t d) noexcept { t += v[d] * m_normalizedDirection[d]; });

        auto length2 = Geometry{};
        detail::static_for<DIMENSION_NO>([&](dim_t d) noexcept { length2 += v[d] * v[d]; });
        auto const dist2 = std::max(Geometry(0), length2 - t * t);

        Geometry currentTolerance;
        if constexpr (isConeToleranceConsidered)
        {
          currentTolerance = std::max(Geometry(0), t) * m_toleranceIncrement + m_minTolerance;
        }
        else
        {
          currentTolerance = m_minTolerance;
        }

        if (dist2 <= (currentTolerance * currentTolerance) && t >= -currentTolerance)
          return PickResult{ .enterDistance = std::max(Geometry(0), t - currentTolerance), .exitDistance = t + currentTolerance };

        return std::nullopt;
      }

    private:
      constexpr RayHitTester() = default;

      template<bool isConeToleranceConsidered = true>
      constexpr std::optional<PickResult> BoxHitTest(const Vector& minDifference, const Vector& maxDifference) const noexcept
      {
        std::optional pickResult =
          PickResult{ .enterDistance = -std::numeric_limits<Geometry>::max(), .exitDistance = std::numeric_limits<Geometry>::max() };

        // plane distances
        std::array<Vector, 2> pd;
        detail::static_for<DIMENSION_NO>(
          [&](dim_t dimensionID) noexcept { pd[0][dimensionID] = minDifference[dimensionID] * m_inverseDirection[dimensionID]; });
        detail::static_for<DIMENSION_NO>(
          [&](dim_t dimensionID) noexcept { pd[1][dimensionID] = maxDifference[dimensionID] * m_inverseDirection[dimensionID]; });

        // Find the largest entering distance and the smallest exiting distance. fmax/fmin handles NaN correctly.
        if (m_hasNaNComponent)
        {
          detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
            if (!m_isZeroDirection.test(dimensionID))
              pickResult->enterDistance = std::fmax(pickResult->enterDistance, pd[m_signInfo[dimensionID]][dimensionID]);
          });
          detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
            if (!m_isZeroDirection.test(dimensionID))
              pickResult->exitDistance = std::fmin(pickResult->exitDistance, pd[1 - m_signInfo[dimensionID]][dimensionID]);
          });
        }
        else
        {
          detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
            pickResult->enterDistance = std::max(pickResult->enterDistance, pd[m_signInfo[dimensionID]][dimensionID]);
          });
          detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
            pickResult->exitDistance = std::min(pickResult->exitDistance, pd[1 - m_signInfo[dimensionID]][dimensionID]);
          });
        }

        // enterDistance/exitDistance is not Nan from here

        // Apply tolerance
        auto exitTolerance = Geometry{};
        if constexpr (isConeToleranceConsidered)
        {
          exitTolerance = std::max(Geometry(0), pickResult->exitDistance) * m_toleranceIncrement + m_minTolerance;

          pickResult->enterDistance -= Geometry(0.5) * (std::max(Geometry(0), pickResult->enterDistance) * m_toleranceIncrement + m_minTolerance);
          pickResult->exitDistance += Geometry(0.5) * (std::max(Geometry(0), pickResult->exitDistance) * m_toleranceIncrement + m_minTolerance);
        }
        else
        { // Numerical inaccuracies could cause false-miss
          exitTolerance = Geometry(0.5) * std::max(Geometry(1), pickResult->exitDistance) * std::numeric_limits<Geometry>::epsilon();

          pickResult->enterDistance -= exitTolerance;
          pickResult->exitDistance += exitTolerance;
        }

        // Only real, ray-direction hit is allowed
        if (pickResult->enterDistance >= pickResult->exitDistance || pickResult->exitDistance <= Geometry(0))
        {
          pickResult = std::nullopt;
          return pickResult;
        }

        // Ray origin inside the box case
        pickResult->enterDistance = std::max(Geometry(0), pickResult->enterDistance);

        // Handle zero direction components
        if (m_hasNaNComponent)
        {
          for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          {
            if (!m_isZeroDirection.test(dimensionID))
              continue;

            if (minDifference[dimensionID] > exitTolerance || maxDifference[dimensionID] < -exitTolerance)
            {
              pickResult.reset();
              return pickResult;
            }
          }
        }

        return pickResult;
      }

    private:
      Vector m_origin;
      Vector m_inverseDirection;
      Vector m_normalizedDirection;
      Geometry m_minTolerance;
      Geometry m_toleranceIncrement;
      std::bitset<DIMENSION_NO> m_signInfo = {};
      std::bitset<DIMENSION_NO> m_isZeroDirection = {};
      bool m_hasNaNComponent = false;
    };
  };
} // namespace OrthoTree::detail
