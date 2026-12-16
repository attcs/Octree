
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

#include <algorithm>
#include <array>
#include <bitset>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <type_traits>
#include <utility>


#include "../detail/common.h"
#include "../detail/utils.h"

#include "concepts.h"

namespace OrthoTree
{
  // Adapters

  // Provides basic accessor and mutator methods for generic geometric types (points, boxes, rays, planes).
  template<dim_t DIMENSION_NO_, typename TVector, typename TBox, typename TRay, typename TPlane, typename TScalar = double, typename TFloatScalar = double>
  struct GeneralBaseGeometryAdapter
  {
    using Scalar = TScalar;
    using FloatScalar = TFloatScalar;
    using Vector = TVector;
    using Box = TBox;
    using Ray = TRay;
    using Plane = TPlane;

    static constexpr dim_t DIMENSION_NO = DIMENSION_NO_;
    static constexpr FloatScalar BASE_TOLERANCE = std::numeric_limits<FloatScalar>::epsilon() * FloatScalar(100);
    static constexpr bool HAS_TRIVIAL_RAW_VECTOR =
      std::is_trivially_default_constructible_v<Vector> && sizeof(Vector) == sizeof(Scalar) * DIMENSION_NO;
    static constexpr bool HAS_TRIVIAL_RAW_BOX =
      std::is_trivially_default_constructible_v<Box> && sizeof(Box) == sizeof(Scalar) * DIMENSION_NO * 2;

    static constexpr Vector MakePoint() noexcept { return {}; };
    static constexpr Scalar GetPointC(Vector const& point, dim_t dimensionID) noexcept { return point[dimensionID]; }
    static constexpr void SetPointC(Vector& point, dim_t dimensionID, TScalar value) noexcept { point[dimensionID] = value; }

    static constexpr Box MakeBox() noexcept { return {}; };
    ORTHOTREE_FORCEINLINE static constexpr Box MakeBox(Vector const& minPoint, Vector const& maxPoint) noexcept
      requires requires { Box{ minPoint, maxPoint }; }
    {
      return Box{ minPoint, maxPoint };
    }
    ORTHOTREE_FORCEINLINE static constexpr Box MakeBoxInverted() noexcept
    {
      Box ext{};
      constexpr auto maxVal = std::numeric_limits<Scalar>::max();
      constexpr auto minVal = std::numeric_limits<Scalar>::lowest();
      detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
        ext.Min[dimensionID] = maxVal;
        ext.Max[dimensionID] = minVal;
      });
      return ext;
    }
    static constexpr Vector const& GetBoxMinPoint(Box const& box) noexcept { return box.Min; }
    static constexpr Scalar GetBoxMinC(Box const& box, dim_t dimensionID) noexcept { return box.Min[dimensionID]; }
    static constexpr Scalar GetBoxMaxC(Box const& box, dim_t dimensionID) noexcept { return box.Max[dimensionID]; }
    static constexpr void SetBoxMinC(Box& box, dim_t dimensionID, TScalar value) noexcept { box.Min[dimensionID] = value; }
    static constexpr void SetBoxMaxC(Box& box, dim_t dimensionID, TScalar value) noexcept { box.Max[dimensionID] = value; }

    static constexpr Vector const& GetRayDirection(Ray const& ray) noexcept { return ray.Direction; }
    static constexpr Vector const& GetRayOrigin(Ray const& ray) noexcept { return ray.Origin; }

    static constexpr Vector const& GetPlaneNormal(Plane const& plane) noexcept { return plane.Normal; }
    static constexpr Scalar GetPlaneOrigoDistance(Plane const& plane) noexcept { return plane.OrigoDistance; }
  };

  // Provides general vector/box/ray/plane operations based on a basic adapter interface.
  // Pass the derived adapter type as TDerived (CRTP) to let inherited operations dispatch to derived overrides (e.g., BLAS/SIMD optimizations).
  template<typename TBaseGeometryAdapter, typename TDerived = void>
  struct GeneralGeometryAdapter : TBaseGeometryAdapter
  {
    using Base = TBaseGeometryAdapter;
    using Self = std::conditional_t<std::is_void_v<TDerived>, GeneralGeometryAdapter, TDerived>;

    using Scalar = Base::Scalar;
    using FloatScalar = Base::FloatScalar;
    using Vector = Base::Vector;
    using Box = Base::Box;
    using Ray = Base::Ray;
    using Plane = Base::Plane;

    static constexpr dim_t DIMENSION_NO = Base::DIMENSION_NO;

    static_assert(BaseGeometryAdapterConcept<Base, DIMENSION_NO, Vector, Box, Ray, Plane, Scalar, FloatScalar>);

  private:
    static constexpr bool HasTrivialRawVectorV = []() consteval {
      if constexpr (requires { Base::HAS_TRIVIAL_RAW_VECTOR; })
        return Base::HAS_TRIVIAL_RAW_VECTOR && std::is_trivially_default_constructible_v<Vector>;
      else
        return false;
    }();

    static constexpr bool HasTrivialRawBoxV = []() consteval {
      if constexpr (requires { Base::HAS_TRIVIAL_RAW_BOX; })
        return Base::HAS_TRIVIAL_RAW_BOX && std::is_trivially_default_constructible_v<Box>;
      else
        return false;
    }();

    template<typename TFill>
    static constexpr Vector BuildPoint(TFill&& fill) noexcept
    {
      if constexpr (HasTrivialRawVectorV)
      {
        if (!std::is_constant_evaluated())
        {
          Vector point;
          fill(point);
          return point;
        }
      }
      auto point = MakePoint();
      fill(point);
      return point;
    }

    template<typename TFill>
    static constexpr Box BuildBox(TFill&& fill) noexcept
    {
      if constexpr (HasTrivialRawBoxV)
      {
        if (!std::is_constant_evaluated())
        {
          Box box;
          fill(box);
          return box;
        }
      }
      auto box = MakeBox();
      fill(box);
      return box;
    }

  public:
    static constexpr Vector MakePoint() noexcept
    {
      if constexpr (requires { Base::MakePoint(); })
        return Base::MakePoint();
      else
        return Vector{};
    }

    static constexpr Box MakeBox() noexcept
    {
      if constexpr (requires { Base::MakeBox(); })
        return Base::MakeBox();
      else
        return Box{};
    }

    ORTHOTREE_FORCEINLINE static constexpr Box MakeBox(Vector const& minPoint, Vector const& maxPoint) noexcept
    {
      if constexpr (requires { Base::MakeBox(minPoint, maxPoint); })
      {
        return Base::MakeBox(minPoint, maxPoint);
      }
      else
      {
        return BuildBox([&](Box& box) noexcept {
          detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
            Base::SetBoxMinC(box, dimensionID, Base::GetPointC(minPoint, dimensionID));
            Base::SetBoxMaxC(box, dimensionID, Base::GetPointC(maxPoint, dimensionID));
          });
        });
      }
    }

    static constexpr Vector MakePointFilled(Scalar value) noexcept
    {
      return BuildPoint([&](Vector& point) noexcept {
        detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept { Base::SetPointC(point, dimensionID, value); });
      });
    }

    static constexpr bool AreBoxesEqualExact(Box const& a, Box const& b) noexcept
    {
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        if (Base::GetBoxMinC(a, dimensionID) != Base::GetBoxMinC(b, dimensionID) ||
            Base::GetBoxMaxC(a, dimensionID) != Base::GetBoxMaxC(b, dimensionID))
          return false;
      }
      return true;
    }

    static constexpr bool AreBoxesEqual(Box const& boxL, Box const& boxR, FloatScalar tolerance) noexcept
    {
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        if (!(std::abs(static_cast<FloatScalar>(Base::GetBoxMinC(boxL, dimensionID)) - static_cast<FloatScalar>(Base::GetBoxMinC(boxR, dimensionID))) <= tolerance) ||
            !(std::abs(static_cast<FloatScalar>(Base::GetBoxMaxC(boxL, dimensionID)) - static_cast<FloatScalar>(Base::GetBoxMaxC(boxR, dimensionID))) <= tolerance))
          return false;
      }
      return true;
    }

    ORTHOTREE_FORCEINLINE static constexpr Vector Add(Vector const& ptL, Vector const& ptR) noexcept
    {
      return BuildPoint([&](Vector& point) noexcept {
        detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
          Base::SetPointC(point, dimensionID, Base::GetPointC(ptL, dimensionID) + Base::GetPointC(ptR, dimensionID));
        });
      });
    }

    ORTHOTREE_FORCEINLINE static constexpr Vector Subtract(Vector const& ptL, Vector const& ptR) noexcept
    {
      return BuildPoint([&](Vector& point) noexcept {
        detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
          Base::SetPointC(point, dimensionID, Base::GetPointC(ptL, dimensionID) - Base::GetPointC(ptR, dimensionID));
        });
      });
    }

    ORTHOTREE_FORCEINLINE static constexpr Vector Multiply(Vector const& v, FloatScalar scalar) noexcept
    {
      return BuildPoint([&](Vector& result) noexcept {
        detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
          Base::SetPointC(result, dimensionID, static_cast<Scalar>(static_cast<FloatScalar>(Base::GetPointC(v, dimensionID)) * scalar));
        });
      });
    }

    static constexpr void MovePoint(Vector& v, Vector const& moveVector) noexcept
    {
      ORTHOTREE_LOOPIVDEP
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        Base::SetPointC(v, dimensionID, Base::GetPointC(v, dimensionID) + Base::GetPointC(moveVector, dimensionID));
    }

    static constexpr void MoveBox(Box& box, Vector const& moveVector) noexcept
    {
      ORTHOTREE_LOOPIVDEP
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        Base::SetBoxMinC(box, dimensionID, Base::GetBoxMinC(box, dimensionID) + Base::GetPointC(moveVector, dimensionID));
        Base::SetBoxMaxC(box, dimensionID, Base::GetBoxMaxC(box, dimensionID) + Base::GetPointC(moveVector, dimensionID));
      }
    }

    ORTHOTREE_FORCEINLINE static constexpr Box MakeBoxInverted() noexcept
    {
      if constexpr (requires { Base::MakeBoxInverted(); })
      {
        return Base::MakeBoxInverted();
      }
      else
      {
        constexpr auto maxVal = std::numeric_limits<Scalar>::max();
        constexpr auto minVal = std::numeric_limits<Scalar>::lowest();
        return BuildBox([&](Box& ext) noexcept {
          detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
            Base::SetBoxMinC(ext, dimensionID, maxVal);
            Base::SetBoxMaxC(ext, dimensionID, minVal);
          });
        });
      }
    }

    static constexpr Box MakeBoxFromPoint(Vector const& point) noexcept
    {
      return BuildBox([&](Box& box) noexcept {
        detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
          auto const v = Base::GetPointC(point, dimensionID);
          Base::SetBoxMinC(box, dimensionID, v);
          Base::SetBoxMaxC(box, dimensionID, v);
        });
      });
    }

    ORTHOTREE_FORCEINLINE static constexpr decltype(auto) GetBoxMinPoint(Box const& box) noexcept
    {
      if constexpr (requires { Base::GetBoxMinPoint(box); })
      {
        return Base::GetBoxMinPoint(box);
      }
      else
      {
        return BuildPoint([&](Vector& minPoint) noexcept {
          detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
            Base::SetPointC(minPoint, dimensionID, Base::GetBoxMinC(box, dimensionID));
          });
        });
      }
    }

    ORTHOTREE_FORCEINLINE static constexpr Vector GetBoxCenter(Box const& box) noexcept
    {
      return BuildPoint([&](Vector& center) noexcept {
        detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
          Base::SetPointC(center, dimensionID, static_cast<Scalar>(Self::GetBoxCenterC(box, dimensionID)));
        });
      });
    }

    static constexpr FloatScalar GetBoxCenterC(Box const& box, dim_t dimensionID) noexcept
    {
      return static_cast<FloatScalar>(Base::GetBoxMinC(box, dimensionID)) * FloatScalar(0.5) +
             static_cast<FloatScalar>(Base::GetBoxMaxC(box, dimensionID)) * FloatScalar(0.5);
    }

    ORTHOTREE_FORCEINLINE static constexpr Vector GetBoxSize(Box const& box) noexcept
    {
      return BuildPoint([&](Vector& sizes) noexcept {
        detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
          Base::SetPointC(sizes, dimensionID, Base::GetBoxMaxC(box, dimensionID) - Base::GetBoxMinC(box, dimensionID));
        });
      });
    }

    ORTHOTREE_FORCEINLINE static constexpr void UniteBoxes(Box& target, Box const& other) noexcept
    {
      detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
        Base::SetBoxMinC(target, dimensionID, std::min(Base::GetBoxMinC(target, dimensionID), Base::GetBoxMinC(other, dimensionID)));
        Base::SetBoxMaxC(target, dimensionID, std::max(Base::GetBoxMaxC(target, dimensionID), Base::GetBoxMaxC(other, dimensionID)));
      });
    }

    ORTHOTREE_FORCEINLINE static constexpr void UniteBoxWithPoint(Box& target, Vector const& point) noexcept
    {
      detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
        auto const p = Base::GetPointC(point, dimensionID);
        Base::SetBoxMinC(target, dimensionID, std::min(Base::GetBoxMinC(target, dimensionID), p));
        Base::SetBoxMaxC(target, dimensionID, std::max(Base::GetBoxMaxC(target, dimensionID), p));
      });
    }

    ORTHOTREE_FORCEINLINE static constexpr Scalar Size2(Vector const& point) noexcept
    {
      auto d2 = Scalar{ 0 };
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const d = Base::GetPointC(point, dimensionID);
        d2 += d * d;
      }
      return d2;
    }

    // FloatScalar: the length of an integer vector is generally not an integer
    static constexpr FloatScalar Size(Vector const& point) noexcept { return std::sqrt(static_cast<FloatScalar>(Self::Size2(point))); }

    ORTHOTREE_FORCEINLINE static constexpr Scalar Dot(Vector const& ptL, Vector const& ptR) noexcept
    {
      auto value = Scalar{};
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        value += Base::GetPointC(ptL, dimensionID) * Base::GetPointC(ptR, dimensionID);

      return value;
    }

    ORTHOTREE_FORCEINLINE static constexpr Scalar Distance2(Vector const& ptL, Vector const& ptR) noexcept
    {
      auto d2 = Scalar{ 0 };
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const d = Base::GetPointC(ptL, dimensionID) - Base::GetPointC(ptR, dimensionID);
        d2 += d * d;
      }
      return d2;
    }

    // FloatScalar: the distance of integer points is generally not an integer
    static constexpr FloatScalar Distance(Vector const& ptL, Vector const& ptR) noexcept
    {
      return std::sqrt(static_cast<FloatScalar>(Self::Distance2(ptL, ptR)));
    }

    struct PointBoxMinMaxDistance
    {
      // Minimum possible distance from the query point to any object contained in the box.
      // If the point lies inside the box, this value is zero.
      FloatScalar min = {};

      // Maximum possible nearest-distance in the worst case.
      // Assumes an object inside the box is placed adversarially so as to maximize
      // its minimum distance to the query point (i.e. the worst-case nearest object).
      FloatScalar minMax = {};
    };
    static constexpr PointBoxMinMaxDistance MinMaxDistance2(Vector const& pt, Box const& box, FloatScalar tolerance) noexcept
    {
      // N. Roussopoulos, S. Kelley, F. Vincent - Nearest Neighbor Queries (1995) DOI.10.1145 / 223784.223794
      // MINMAXDIST

      // Squared distances are accumulated in Scalar, which is exact for integer scalars
      Scalar min2 = {};
      Scalar minMax2 = {};
      Scalar farthestInsideDistance2 = std::numeric_limits<Scalar>::max();
      Scalar largestMinMax2Difference = {};
      auto isInside = true;
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        const auto v = Base::GetPointC(pt, dimensionID);
        const auto minC = Base::GetBoxMinC(box, dimensionID);
        const auto maxC = Base::GetBoxMaxC(box, dimensionID);

        const auto minDist = v - minC;
        const auto maxDist = maxC - v;

        bool isInsideInComponent = (-tolerance <= minDist && -tolerance <= maxDist);
        isInside &= isInsideInComponent;

        auto minDist2 = minDist * minDist;
        auto maxDist2 = maxDist * maxDist;

        if (maxDist2 < minDist2)
          std::swap(minDist2, maxDist2);

        if (isInside)
          farthestInsideDistance2 = std::min(farthestInsideDistance2, maxDist2);

        if (!isInsideInComponent)
          min2 += minDist2;

        largestMinMax2Difference = std::max(largestMinMax2Difference, maxDist2 - minDist2);
        minMax2 += maxDist2;
      }

      if (isInside)
        return { FloatScalar{}, static_cast<FloatScalar>(farthestInsideDistance2) };

      return { static_cast<FloatScalar>(min2), static_cast<FloatScalar>(minMax2 - largestMinMax2Difference) };
    }

    static constexpr PointBoxMinMaxDistance MinMaxDistance(Vector const& pt, Box const& box, FloatScalar tolerance) noexcept
    {
      auto dist = Self::MinMaxDistance2(pt, box, tolerance);
      dist.min = std::sqrt(dist.min);
      dist.minMax = std::sqrt(dist.minMax);
      return dist;
    }

    static constexpr bool ArePointsEqual(Vector const& ptL, Vector const& ptR, FloatScalar tolerance) noexcept
    {
      return Self::Distance2(ptL, ptR) <= tolerance * tolerance;
    }

    static constexpr bool IsNormalizedVector(Vector const& normal) noexcept { return std::abs(Self::Size2(normal) - 1.0) < 0.000001; }

    ORTHOTREE_FORCEINLINE static constexpr bool DoesBoxContainPoint(Box const& box, Vector const& point, FloatScalar tolerance = Base::BASE_TOLERANCE) noexcept
    {
      if (tolerance != 0.0)
      {
        assert(tolerance > 0);
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          if (!(Base::GetBoxMinC(box, dimensionID) - tolerance < Base::GetPointC(point, dimensionID) &&
                Base::GetPointC(point, dimensionID) < Base::GetBoxMaxC(box, dimensionID) + tolerance))
            return false;
      }
      else
      {
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          if (!(Base::GetBoxMinC(box, dimensionID) <= Base::GetPointC(point, dimensionID) &&
                Base::GetPointC(point, dimensionID) <= Base::GetBoxMaxC(box, dimensionID)))
            return false;
      }
      return true;
    }

    ORTHOTREE_FORCEINLINE static constexpr bool DoesBoxContainPoint(Vector const& minPoint, Vector const& size, Vector const& point, FloatScalar tolerance = Base::BASE_TOLERANCE) noexcept
    {
      if (detail::isnan(tolerance))
        return false;

      if (tolerance != FloatScalar(0))
      {
        assert(tolerance > FloatScalar(0));
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        {
          auto const halfSize = static_cast<FloatScalar>(Base::GetPointC(size, dimensionID)) * FloatScalar(0.5);
          auto const pointDistance = std::abs(
            static_cast<FloatScalar>(Base::GetPointC(point, dimensionID)) - static_cast<FloatScalar>(Base::GetPointC(minPoint, dimensionID)) - halfSize);
          if (!(pointDistance < halfSize + tolerance))
            return false;
        }
      }
      else
      {
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        {
          auto const halfSize = static_cast<FloatScalar>(Base::GetPointC(size, dimensionID)) * FloatScalar(0.5);
          auto const pointDistance = std::abs(
            static_cast<FloatScalar>(Base::GetPointC(point, dimensionID)) - static_cast<FloatScalar>(Base::GetPointC(minPoint, dimensionID)) - halfSize);
          if (!(pointDistance <= halfSize))
            return false;
        }
      }
      return true;
    }

    ORTHOTREE_FORCEINLINE static constexpr bool DoesBoxContainBox(FloatScalar rangeMin, FloatScalar rangeMax, FloatScalar boxMin, FloatScalar boxMax, FloatScalar tolerance) noexcept
    {
      if (!(rangeMin - tolerance <= boxMin) || !(boxMin <= rangeMax + tolerance))
        return false;

      if (!(rangeMin - tolerance <= boxMax) || !(boxMax <= rangeMax + tolerance))
        return false;

      return true;
    }

    ORTHOTREE_FORCEINLINE static constexpr bool DoesBoxContainBox(Box const& range, Box const& box, FloatScalar tolerance = Base::BASE_TOLERANCE) noexcept
    {
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        if (!DoesBoxContainBox(
              static_cast<FloatScalar>(Base::GetBoxMinC(range, dimensionID)),
              static_cast<FloatScalar>(Base::GetBoxMaxC(range, dimensionID)),
              static_cast<FloatScalar>(Base::GetBoxMinC(box, dimensionID)),
              static_cast<FloatScalar>(Base::GetBoxMaxC(box, dimensionID)),
              tolerance))
        {
          return false;
        }
      }
      return true;
    }

    ORTHOTREE_FORCEINLINE static constexpr bool DoesBoxContainBox(Box const& range, Vector const& minPoint, Vector const& size, FloatScalar tolerance = Base::BASE_TOLERANCE) noexcept
    {
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const boxMin = static_cast<FloatScalar>(Base::GetPointC(minPoint, dimensionID));
        auto const boxMax = boxMin + static_cast<FloatScalar>(Base::GetPointC(size, dimensionID));
        if (!DoesBoxContainBox(
              static_cast<FloatScalar>(Base::GetBoxMinC(range, dimensionID)),
              static_cast<FloatScalar>(Base::GetBoxMaxC(range, dimensionID)),
              boxMin,
              boxMax,
              tolerance))
        {
          return false;
        }
      }
      return true;
    }

    ORTHOTREE_FORCEINLINE static constexpr bool AreBoxesOverlappingStrict(Box const& a, Box const& b) noexcept
    {
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        if (!(Base::GetBoxMinC(a, dimensionID) < Base::GetBoxMaxC(b, dimensionID)) || !(Base::GetBoxMinC(b, dimensionID) < Base::GetBoxMaxC(a, dimensionID)))
          return false;
      }
      return true;
    }

    ORTHOTREE_FORCEINLINE static constexpr bool AreBoxesOverlappingWithTolerance(Box const& a, Box const& b, FloatScalar tolerance) noexcept
    {
      if (tolerance >= FloatScalar(0))
        return Self::AreBoxesOverlappingStrict(a, b);
      if (detail::isnan(tolerance))
        return false;

      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const aMin = static_cast<FloatScalar>(Base::GetBoxMinC(a, dimensionID));
        auto const aMax = static_cast<FloatScalar>(Base::GetBoxMaxC(a, dimensionID));
        auto const bMin = static_cast<FloatScalar>(Base::GetBoxMinC(b, dimensionID));
        auto const bMax = static_cast<FloatScalar>(Base::GetBoxMaxC(b, dimensionID));
        if (!(aMin <= aMax) || !(bMin <= bMax))
          return false;
        if (!(aMin + tolerance < bMax) || !(bMin + tolerance < aMax))
          return false;
      }
      return true;
    }

    ORTHOTREE_FORCEINLINE static constexpr bool AreBoxesOverlappingByMinPoint(
      Vector const& minLhs, Vector const& sizeLhs, Vector const& minRhs, Vector const& sizeRhs, FloatScalar tolerance) noexcept
    {
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const lMin = static_cast<FloatScalar>(Base::GetPointC(minLhs, dimensionID));
        auto const rMin = static_cast<FloatScalar>(Base::GetPointC(minRhs, dimensionID));
        auto const maxLhs = lMin + static_cast<FloatScalar>(Base::GetPointC(sizeLhs, dimensionID));
        auto const maxRhs = rMin + static_cast<FloatScalar>(Base::GetPointC(sizeRhs, dimensionID));

        if (!(rMin - tolerance < maxLhs) || !(lMin - tolerance < maxRhs))
          return false;
      }
      return true;
    }

    static constexpr bool AreBoxesWithinDistance(Box const& a, Box const& b, FloatScalar maxDistance) noexcept
    {
      if (detail::isnan(maxDistance))
        return false;

      auto const tol = maxDistance > FloatScalar(0) ? maxDistance : FloatScalar(0);
      auto const tol2 = tol * tol;
      FloatScalar dist2 = {};
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const aMin = static_cast<FloatScalar>(Base::GetBoxMinC(a, dimensionID));
        auto const aMax = static_cast<FloatScalar>(Base::GetBoxMaxC(a, dimensionID));
        auto const bMin = static_cast<FloatScalar>(Base::GetBoxMinC(b, dimensionID));
        auto const bMax = static_cast<FloatScalar>(Base::GetBoxMaxC(b, dimensionID));
        if (!(aMin <= aMax) || !(bMin <= bMax))
          return false;

        auto const gap = std::max(aMin - bMax, bMin - aMax);
        if (gap > FloatScalar(0))
        {
          if (gap > tol)
            return false;
          dist2 += gap * gap;
        }
      }
      return dist2 <= tol2;
    }

    static constexpr bool IsPointWithinBoxDistance(Vector const& point, Box const& box, FloatScalar maxDistance) noexcept
    {
      if (detail::isnan(maxDistance))
        return false;

      auto const tol = maxDistance > FloatScalar(0) ? maxDistance : FloatScalar(0);
      auto const tol2 = tol * tol;
      FloatScalar dist2 = {};
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const bMin = static_cast<FloatScalar>(Base::GetBoxMinC(box, dimensionID));
        auto const bMax = static_cast<FloatScalar>(Base::GetBoxMaxC(box, dimensionID));
        if (!(bMin <= bMax))
          return false;

        auto const p = static_cast<FloatScalar>(Base::GetPointC(point, dimensionID));
        if (detail::isnan(p))
          return false;

        auto const gap = std::max(bMin - p, p - bMax);
        if (gap > FloatScalar(0))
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
      constexpr auto relSlack = std::numeric_limits<FloatScalar>::epsilon() * FloatScalar(4);
      constexpr auto absSlack = static_cast<FloatScalar>(Base::BASE_TOLERANCE);
      constexpr auto maxVal = std::numeric_limits<FloatScalar>::max();
      auto const absC = [](FloatScalar v) noexcept { return v < FloatScalar(0) ? -v : v; };

      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const bMin = static_cast<FloatScalar>(Base::GetBoxMinC(box, dimensionID));
        auto const bMax = static_cast<FloatScalar>(Base::GetBoxMaxC(box, dimensionID));
        if (!(bMin <= bMax) || bMin == maxVal)
          return box;

        auto const mag = std::max(absC(bMin), absC(bMax));
        auto const slack = std::max(absSlack, mag * relSlack);
        if (detail::isfinite(slack))
        {
          Base::SetBoxMinC(box, dimensionID, static_cast<Scalar>(bMin - slack));
          Base::SetBoxMaxC(box, dimensionID, static_cast<Scalar>(bMax + slack));
        }
      }
      return box;
    }

    static constexpr bool IsAlmostEqual(FloatScalar lhs, FloatScalar rhs, FloatScalar tolerance) noexcept { return std::abs(lhs - rhs) <= tolerance; }
    static constexpr bool IsLess(FloatScalar lhs, FloatScalar rhs, FloatScalar tolerance) noexcept { return lhs + tolerance < rhs; }
    static constexpr bool IsAlmostEqualS(Scalar lhs, Scalar rhs, FloatScalar tolerance) noexcept
    {
      return Self::IsAlmostEqual(FloatScalar(lhs), FloatScalar(rhs), tolerance);
    }
    static constexpr bool IsLessS(Scalar lhs, Scalar rhs, FloatScalar tolerance) noexcept
    {
      return Self::IsLess(FloatScalar(lhs), FloatScalar(rhs), tolerance);
    }

    enum class EBoxRelation
    {
      Overlapped = -1,
      Adjecent = 0,
      Separated = 1
    };
    static constexpr EBoxRelation GetBoxRelation(Box const& e1, Box const& e2, FloatScalar tolerance) noexcept
    {
      enum EBoxRelationCandidate : uint8_t
      {
        OverlappedC = 0x1,
        AdjecentC = 0x2,
        SeparatedC = 0x4
      };
      uint8_t rel = 0;

      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        if (
          Self::IsLessS(Base::GetBoxMinC(e1, dimensionID), Base::GetBoxMaxC(e2, dimensionID), tolerance) &&
          Self::IsLessS(Base::GetBoxMinC(e2, dimensionID), Base::GetBoxMaxC(e1, dimensionID), tolerance))
          rel |= EBoxRelationCandidate::OverlappedC;
        else if (
          Self::IsAlmostEqualS(Base::GetBoxMinC(e1, dimensionID), Base::GetBoxMaxC(e2, dimensionID), tolerance) ||
          Self::IsAlmostEqualS(Base::GetBoxMaxC(e1, dimensionID), Base::GetBoxMinC(e2, dimensionID), tolerance))
          rel |= EBoxRelationCandidate::AdjecentC;
        else
          return EBoxRelation::Separated;
      }

      return (rel & EBoxRelationCandidate::AdjecentC) ? EBoxRelation::Adjecent : EBoxRelation::Overlapped;
    }

    ORTHOTREE_FORCEINLINE static constexpr bool AreBoxesOverlappedStrict(Box const& e1, Box const& e2, FloatScalar tolerance) noexcept
    {
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        if (
          !Self::IsLessS(Base::GetBoxMinC(e1, dimensionID), Base::GetBoxMaxC(e2, dimensionID), tolerance) ||
          !Self::IsLessS(Base::GetBoxMinC(e2, dimensionID), Base::GetBoxMaxC(e1, dimensionID), tolerance))
          return false;
      }

      return true;
    }

    ORTHOTREE_FORCEINLINE static constexpr bool AreBoxesOverlapped(
      Box const& e1, Box const& e2, bool e1_must_contain_e2 = true, bool fOverlapPtTouchAllowed = false, FloatScalar tolerance = Base::BASE_TOLERANCE) noexcept
    {
      if (e1_must_contain_e2)
      {
        return Self::DoesBoxContainBox(e1, e2, tolerance);
      }
      else
      {
        if (!fOverlapPtTouchAllowed)
          return Self::AreBoxesOverlappedStrict(e1, e2, tolerance);

        auto const rel = Self::GetBoxRelation(e1, e2, tolerance);
        return rel == EBoxRelation::Adjecent || rel == EBoxRelation::Overlapped;
      }
    }

    // Get point-Hyperplane relation (Plane equation: dotProduct(planeNormal, point) = distanceOfOrigo)
    ORTHOTREE_FORCEINLINE static constexpr PlaneRelation GetPointPlaneRelation(Vector const& point, Scalar distanceOfOrigo, Vector const& planeNormal, FloatScalar tolerance) noexcept
    {
      assert(Self::IsNormalizedVector(planeNormal));

      auto const pointProjected = Self::Dot(planeNormal, point);
      if (detail::isnan(pointProjected) || detail::isnan(distanceOfOrigo) || detail::isnan(tolerance))
        return PlaneRelation::Negative;

      if (pointProjected < distanceOfOrigo - tolerance)
        return PlaneRelation::Negative;

      if (pointProjected > distanceOfOrigo + tolerance)
        return PlaneRelation::Positive;

      return PlaneRelation::Hit;
    }

    ORTHOTREE_FORCEINLINE static constexpr PlaneRelation GetBoxPlaneRelation(
      Vector const& minPoint, Vector const& size, FloatScalar distanceOfOrigo, Vector const& planeNormal, FloatScalar tolerance) noexcept
    {
      assert(Self::IsNormalizedVector(planeNormal));

      auto radiusProjected = FloatScalar(tolerance);
      auto centerDot = FloatScalar(0);
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const halfSize = static_cast<FloatScalar>(Base::GetPointC(size, dimensionID)) * FloatScalar(0.5);
        auto const center = static_cast<FloatScalar>(Base::GetPointC(minPoint, dimensionID)) + halfSize;
        auto const n = static_cast<FloatScalar>(Base::GetPointC(planeNormal, dimensionID));
        radiusProjected += halfSize * std::abs(n);
        centerDot += center * n;
      }
      auto const centerProjected = centerDot - distanceOfOrigo;
      if (detail::isnan(centerProjected) || detail::isnan(radiusProjected))
        return PlaneRelation::Negative;

      if (centerProjected + radiusProjected < FloatScalar(0))
        return PlaneRelation::Negative;

      if (centerProjected - radiusProjected > FloatScalar(0))
        return PlaneRelation::Positive;

      return PlaneRelation::Hit;
    }

    ORTHOTREE_FORCEINLINE static constexpr PlaneRelation GetBoxPlaneRelation(
      Box const& box, FloatScalar distanceOfOrigo, Vector const& planeNormal, FloatScalar tolerance) noexcept
    {
      assert(Self::IsNormalizedVector(planeNormal));

      auto radiusProjected = FloatScalar(tolerance);
      auto centerDot = FloatScalar(0);
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        auto const minC = static_cast<FloatScalar>(Base::GetBoxMinC(box, dimensionID));
        auto const maxC = static_cast<FloatScalar>(Base::GetBoxMaxC(box, dimensionID));
        auto const halfSize = (maxC - minC) * FloatScalar(0.5);
        auto const center = minC + halfSize;
        auto const n = static_cast<FloatScalar>(Base::GetPointC(planeNormal, dimensionID));
        radiusProjected += halfSize * std::abs(n);
        centerDot += center * n;
      }
      auto const centerProjected = centerDot - distanceOfOrigo;
      if (detail::isnan(centerProjected) || detail::isnan(radiusProjected))
        return PlaneRelation::Negative;

      if (centerProjected + radiusProjected < FloatScalar(0))
        return PlaneRelation::Negative;

      if (centerProjected - radiusProjected > FloatScalar(0))
        return PlaneRelation::Positive;

      return PlaneRelation::Hit;
    }

    ORTHOTREE_FORCEINLINE static FloatScalar GetBoxWallDistance(Vector const& searchPoint, Vector const& minPoint, Vector const& size, bool isInsideConsideredAsZero) noexcept
    {
      std::array<FloatScalar, DIMENSION_NO> centerDistance{};
      std::array<FloatScalar, DIMENSION_NO> halfSize{};
      bool isInside = true;
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
      {
        halfSize[dimensionID] = static_cast<FloatScalar>(Base::GetPointC(size, dimensionID)) * FloatScalar(0.5);
        centerDistance[dimensionID] = std::abs(
          static_cast<FloatScalar>(Base::GetPointC(minPoint, dimensionID)) + halfSize[dimensionID] -
          static_cast<FloatScalar>(Base::GetPointC(searchPoint, dimensionID)));
        isInside &= centerDistance[dimensionID] <= halfSize[dimensionID];
      }

      if (isInside)
      {
        if (isInsideConsideredAsZero)
          return FloatScalar{};

        auto minWallDistance = halfSize[0];
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          minWallDistance = std::min(minWallDistance, halfSize[dimensionID] - centerDistance[dimensionID]);
        return minWallDistance;
      }
      else
      {
        FloatScalar d2 = {};
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        {
          auto const d = std::max(FloatScalar{}, centerDistance[dimensionID] - halfSize[dimensionID]);
          d2 += d * d;
        }
        return std::sqrt(d2);
      }
    }

    static constexpr FloatScalar GetBoxExtentSum(Box const& box) noexcept
    {
      FloatScalar sum = {};
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        sum += static_cast<FloatScalar>(Base::GetBoxMaxC(box, dimensionID) - Base::GetBoxMinC(box, dimensionID));
      return sum;
    }

    static constexpr FloatScalar GetBoxVolume(Box const& range) noexcept
    {
      FloatScalar volume = FloatScalar(1);
      for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        volume *= static_cast<FloatScalar>(Base::GetBoxMaxC(range, dimensionID) - Base::GetBoxMinC(range, dimensionID));
      return volume;
    }

    static constexpr FloatScalar GetBoxSurfaceArea(Box const& range) noexcept
    {
      if constexpr (DIMENSION_NO == 2)
      {
        return (static_cast<FloatScalar>(Base::GetBoxMaxC(range, 0) - Base::GetBoxMinC(range, 0)) +
                static_cast<FloatScalar>(Base::GetBoxMaxC(range, 1) - Base::GetBoxMinC(range, 1))) *
               FloatScalar(2);
      }
      else if constexpr (DIMENSION_NO == 3)
      {
        auto const dx = static_cast<FloatScalar>(Base::GetBoxMaxC(range, 0) - Base::GetBoxMinC(range, 0));
        auto const dy = static_cast<FloatScalar>(Base::GetBoxMaxC(range, 1) - Base::GetBoxMinC(range, 1));
        auto const dz = static_cast<FloatScalar>(Base::GetBoxMaxC(range, 2) - Base::GetBoxMinC(range, 2));
        return (dx * dy + dy * dz + dz * dx) * FloatScalar(2);
      }
      else
      {
        FloatScalar surfaceArea = FloatScalar(0);
        detail::static_for<DIMENSION_NO>([&](auto dimensionID) {
          FloatScalar faceArea = FloatScalar(1);
          detail::static_for<DIMENSION_NO>([&](auto otherDimID) {
            if (otherDimID != dimensionID)
              faceArea *= static_cast<FloatScalar>(Base::GetBoxMaxC(range, otherDimID) - Base::GetBoxMinC(range, otherDimID));
          });
          surfaceArea += faceArea;
        });
        return surfaceArea * FloatScalar(2);
      }
    }

    class RayHitTester
    {
      using FloatVector = std::array<FloatScalar, DIMENSION_NO>;

    public:
      constexpr static std::optional<RayHitTester> Make(
        Vector const& origin, Vector const& normalizedDirection, FloatScalar minTolerance, FloatScalar toleranceIncrement) noexcept
      {
        if (detail::isnan(minTolerance) || detail::isnan(toleranceIncrement))
          return std::nullopt;

        if (!Self::IsNormalizedVector(normalizedDirection))
        {
          assert(false && "Normalized vector is required for Ray direction!");
          return std::nullopt;
        }

        auto boxPickTester = std::optional<RayHitTester>(std::in_place, RayHitTester{});
        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          boxPickTester->m_origin[dimensionID] = static_cast<FloatScalar>(Base::GetPointC(origin, dimensionID));

        boxPickTester->m_minTolerance = minTolerance;
        boxPickTester->m_toleranceIncrement = toleranceIncrement;
        boxPickTester->m_hasTolerance = (minTolerance > FloatScalar(0)) || (toleranceIncrement > FloatScalar(0));

        detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
          boxPickTester->m_normalizedDirection[dimensionID] = static_cast<FloatScalar>(Base::GetPointC(normalizedDirection, dimensionID));
        });

        for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
        {
          auto const nd = static_cast<FloatScalar>(Base::GetPointC(normalizedDirection, dimensionID));
          auto const isNanCompnent = std::fabs(nd) < FloatScalar(2) * std::numeric_limits<FloatScalar>::epsilon();
          boxPickTester->m_inverseDirection[dimensionID] = isNanCompnent ? std::numeric_limits<FloatScalar>::quiet_NaN() : (FloatScalar(1) / nd);
          boxPickTester->m_signInfo.set(dimensionID, nd < 0);
          boxPickTester->m_isZeroDirection.set(dimensionID, isNanCompnent);
          boxPickTester->m_hasNaNComponent |= isNanCompnent;
        }

        return boxPickTester;
      }

      struct PickResult
      {
        FloatScalar enterDistance, exitDistance;
      };

      template<bool isConeToleranceConsidered = true>
      ORTHOTREE_FORCEINLINE constexpr std::optional<PickResult> Hit(Vector const& minPoint, Vector const& size) const noexcept
      {
        FloatVector minDifference, maxDifference;
        detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
          auto const minC = static_cast<FloatScalar>(Base::GetPointC(minPoint, dimensionID));
          minDifference[dimensionID] = minC - m_origin[dimensionID];
          maxDifference[dimensionID] = minC + static_cast<FloatScalar>(Base::GetPointC(size, dimensionID)) - m_origin[dimensionID];
        });

        return BoxHitTest<isConeToleranceConsidered>(minDifference, maxDifference);
      }

      template<bool isConeToleranceConsidered = true>
      ORTHOTREE_FORCEINLINE constexpr std::optional<PickResult> Hit(Box const& box) const noexcept
      {
        FloatVector minDifference, maxDifference;
        detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
          minDifference[dimensionID] = static_cast<FloatScalar>(Base::GetBoxMinC(box, dimensionID)) - m_origin[dimensionID];
          maxDifference[dimensionID] = static_cast<FloatScalar>(Base::GetBoxMaxC(box, dimensionID)) - m_origin[dimensionID];
        });

        return BoxHitTest<isConeToleranceConsidered>(minDifference, maxDifference);
      }

      template<bool isConeToleranceConsidered = true>
      constexpr std::optional<PickResult> Hit(Vector const& point) const noexcept
      {
        FloatVector v;
        detail::static_for<DIMENSION_NO>([&](dim_t d) noexcept { v[d] = static_cast<FloatScalar>(Base::GetPointC(point, d)) - m_origin[d]; });

        auto t = FloatScalar{};
        detail::static_for<DIMENSION_NO>([&](dim_t d) noexcept { t += v[d] * m_normalizedDirection[d]; });

        auto length2 = FloatScalar{};
        detail::static_for<DIMENSION_NO>([&](dim_t d) noexcept { length2 += v[d] * v[d]; });
        auto const dist2 = std::max(FloatScalar(0), length2 - t * t);

        FloatScalar currentTolerance;
        if constexpr (isConeToleranceConsidered)
        {
          currentTolerance = std::max(FloatScalar(0), t) * m_toleranceIncrement + m_minTolerance;
        }
        else
        {
          currentTolerance = m_minTolerance;
        }

        if (dist2 <= (currentTolerance * currentTolerance) && t >= -currentTolerance)
          return PickResult{ .enterDistance = std::max(FloatScalar(0), t - currentTolerance), .exitDistance = t + currentTolerance };

        return std::nullopt;
      }

    private:
      constexpr RayHitTester() = default;

      // Performance note: BoxHitTest is on the hottest per-node and per-entity path of RayIntersected*.
      // Keep zero-tolerance rays on the single-pass BoxHitTestNoTolerance path (avoiding the tCenter/tHalfExtent
      // projection and second slab loop, which caused a >2x regression when run unconditionally) and keep
      // ORTHOTREE_FORCEINLINE + hoisted !m_hasNaNComponent branches intact.
      template<bool isConeToleranceConsidered = true>
      ORTHOTREE_FORCEINLINE constexpr std::optional<PickResult> BoxHitTest(FloatVector const& minDifference, FloatVector const& maxDifference) const noexcept
      {
        if constexpr (!isConeToleranceConsidered)
        {
          return BoxHitTestNoTolerance(minDifference, maxDifference);
        }
        else
        {
          if (!m_hasTolerance)
            return BoxHitTestNoTolerance(minDifference, maxDifference);

          // plane distances
          std::array<FloatVector, 2> pd;
          auto rawEnter = -std::numeric_limits<FloatScalar>::max();
          auto rawExit = std::numeric_limits<FloatScalar>::max();

          if (!m_hasNaNComponent)
          {
            detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
              auto const invDir = m_inverseDirection[dimensionID];
              pd[0][dimensionID] = minDifference[dimensionID] * invDir;
              pd[1][dimensionID] = maxDifference[dimensionID] * invDir;
              rawEnter = std::max(rawEnter, pd[m_signInfo[dimensionID]][dimensionID]);
              rawExit = std::min(rawExit, pd[1 - m_signInfo[dimensionID]][dimensionID]);
            });
          }
          else
          {
            detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
              if (m_isZeroDirection.test(dimensionID))
                return;

              auto const invDir = m_inverseDirection[dimensionID];
              pd[0][dimensionID] = minDifference[dimensionID] * invDir;
              pd[1][dimensionID] = maxDifference[dimensionID] * invDir;
              rawEnter = std::max(rawEnter, pd[m_signInfo[dimensionID]][dimensionID]);
              rawExit = std::min(rawExit, pd[1 - m_signInfo[dimensionID]][dimensionID]);
            });
          }

          auto tCenter = FloatScalar{};
          auto tHalfExtent = FloatScalar{};
          detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
            auto const n = m_normalizedDirection[dimensionID];
            tCenter += FloatScalar(0.5) * (minDifference[dimensionID] + maxDifference[dimensionID]) * n;
            tHalfExtent += FloatScalar(0.5) * (maxDifference[dimensionID] - minDifference[dimensionID]) * std::abs(n);
          });
          auto const tRef = std::max(FloatScalar(0), std::max(rawExit, tCenter));
          auto const exitTolerance = tRef * m_toleranceIncrement + m_minTolerance;

          auto const tMaxAlongRay = tCenter + tHalfExtent;
          if (!(tMaxAlongRay + FloatScalar(0.5) * exitTolerance > FloatScalar(0)))
            return std::nullopt;

          auto const epsSlack = FloatScalar(0.5) * std::max(FloatScalar(1), rawExit) * std::numeric_limits<FloatScalar>::epsilon();
          auto const lateralTol = std::max(exitTolerance, epsSlack);

          auto enterDistance = -std::numeric_limits<FloatScalar>::max();
          auto exitDistance = std::numeric_limits<FloatScalar>::max();
          if (!m_hasNaNComponent)
          {
            detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
              auto const slabTol = lateralTol * std::abs(m_inverseDirection[dimensionID]);
              enterDistance = std::max(enterDistance, pd[m_signInfo[dimensionID]][dimensionID] - slabTol);
              exitDistance = std::min(exitDistance, pd[1 - m_signInfo[dimensionID]][dimensionID] + slabTol);
            });
          }
          else
          {
            detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
              if (m_isZeroDirection.test(dimensionID))
                return;

              auto const slabTol = lateralTol * std::abs(m_inverseDirection[dimensionID]);
              enterDistance = std::max(enterDistance, pd[m_signInfo[dimensionID]][dimensionID] - slabTol);
              exitDistance = std::min(exitDistance, pd[1 - m_signInfo[dimensionID]][dimensionID] + slabTol);
            });
          }

          // Only real, ray-direction hit is allowed
          if (!(enterDistance < exitDistance) || !(exitDistance > FloatScalar(0)))
            return std::nullopt;

          // Ray origin inside the box case
          enterDistance = std::max(FloatScalar(0), enterDistance);

          // Handle zero direction components
          if (m_hasNaNComponent)
          {
            for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
            {
              if (!m_isZeroDirection.test(dimensionID))
                continue;

              if (!(minDifference[dimensionID] <= exitTolerance) || !(maxDifference[dimensionID] >= -exitTolerance))
                return std::nullopt;
            }
          }

          return PickResult{ .enterDistance = enterDistance, .exitDistance = exitDistance };
        }
      }

      // Fast single-pass slab test for zero-tolerance rays.
      // The negated comparisons (!(t0 < t1), !(lo <= rawEnter), !(hi >= rawExit)) intentionally propagate NaN
      // box coordinates into rawEnter/rawExit so NaN inputs fail closed at the final comparison with zero extra
      // per-axis isnan() checks (do not replace with std::min/std::max or add per-axis isnan loops).
      ORTHOTREE_FORCEINLINE constexpr std::optional<PickResult> BoxHitTestNoTolerance(FloatVector const& minDifference, FloatVector const& maxDifference) const noexcept
      {
        auto rawEnter = -std::numeric_limits<FloatScalar>::max();
        auto rawExit = std::numeric_limits<FloatScalar>::max();

        if (!m_hasNaNComponent)
        {
          detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
            auto const invDir = m_inverseDirection[dimensionID];
            auto const t0 = minDifference[dimensionID] * invDir;
            auto const t1 = maxDifference[dimensionID] * invDir;
            auto const lo = (t0 < t1) ? t0 : t1;
            auto const hi = !(t0 < t1) ? t0 : t1;
            rawEnter = !(lo <= rawEnter) ? lo : rawEnter;
            rawExit = !(hi >= rawExit) ? hi : rawExit;
          });
        }
        else
        {
          detail::static_for<DIMENSION_NO>([&](dim_t dimensionID) noexcept {
            if (m_isZeroDirection.test(dimensionID))
              return;

            auto const invDir = m_inverseDirection[dimensionID];
            auto const t0 = minDifference[dimensionID] * invDir;
            auto const t1 = maxDifference[dimensionID] * invDir;
            auto const lo = (t0 < t1) ? t0 : t1;
            auto const hi = !(t0 < t1) ? t0 : t1;
            rawEnter = !(lo <= rawEnter) ? lo : rawEnter;
            rawExit = !(hi >= rawExit) ? hi : rawExit;
          });
        }

        // Numerical inaccuracies could cause false-miss (also handles flat zero-thickness AABBs)
        auto const exitTolerance = FloatScalar(0.5) * std::max(FloatScalar(1), rawExit) * std::numeric_limits<FloatScalar>::epsilon();
        auto const enterDistance = rawEnter - exitTolerance;
        auto const exitDistance = rawExit + exitTolerance;

        if (!(enterDistance < exitDistance) || !(exitDistance > FloatScalar(0)))
          return std::nullopt;

        if (m_hasNaNComponent)
        {
          for (dim_t dimensionID = 0; dimensionID < DIMENSION_NO; ++dimensionID)
          {
            if (!m_isZeroDirection.test(dimensionID))
              continue;

            if (!(minDifference[dimensionID] <= exitTolerance) || !(maxDifference[dimensionID] >= -exitTolerance))
              return std::nullopt;
          }
        }

        return PickResult{ .enterDistance = std::max(FloatScalar(0), enterDistance), .exitDistance = exitDistance };
      }

    private:
      FloatVector m_origin;
      FloatVector m_inverseDirection;
      FloatVector m_normalizedDirection;
      FloatScalar m_minTolerance;
      FloatScalar m_toleranceIncrement;
      std::bitset<DIMENSION_NO> m_signInfo = {};
      std::bitset<DIMENSION_NO> m_isZeroDirection = {};
      bool m_hasNaNComponent = false;
      bool m_hasTolerance = false;
    };
  };


  template<dim_t DIMENSION_NO, typename TVector, typename TBox, typename TRay, typename TPlane, typename TScalar = double>
  using GeneralGeometryAdapterTemplate = GeneralGeometryAdapter<
    GeneralBaseGeometryAdapter<DIMENSION_NO, TVector, TBox, TRay, TPlane, TScalar, std::conditional_t<std::is_integral_v<TScalar>, float, TScalar>>>;

  template<dim_t DIMENSION_NO, typename TScalar = double>
  using VectorND = std::array<TScalar, DIMENSION_NO>;

  template<dim_t DIMENSION_NO, typename TScalar = double>
  using PointND = VectorND<DIMENSION_NO, TScalar>;

  template<dim_t DIMENSION_NO, typename TScalar = double>
  struct BoundingBoxND
  {
    VectorND<DIMENSION_NO, TScalar> Min;
    VectorND<DIMENSION_NO, TScalar> Max;
  };

  template<dim_t DIMENSION_NO, typename TScalar = double>
  struct RayND
  {
    VectorND<DIMENSION_NO, TScalar> Origin;
    VectorND<DIMENSION_NO, TScalar> Direction;
  };

  template<dim_t DIMENSION_NO, typename TScalar = double>
  struct PlaneND
  {
    TScalar OrigoDistance;
    VectorND<DIMENSION_NO, TScalar> Normal;
  };


  // Geometry aliases
  using BaseGeometryType = double;
  using Vector1D = OrthoTree::VectorND<1, BaseGeometryType>;
  using Vector2D = OrthoTree::VectorND<2, BaseGeometryType>;
  using Vector3D = OrthoTree::VectorND<3, BaseGeometryType>;
  using Point1D = OrthoTree::PointND<1, BaseGeometryType>;
  using Point2D = OrthoTree::PointND<2, BaseGeometryType>;
  using Point3D = OrthoTree::PointND<3, BaseGeometryType>;
  using BoundingBox1D = OrthoTree::BoundingBoxND<1, BaseGeometryType>;
  using BoundingBox2D = OrthoTree::BoundingBoxND<2, BaseGeometryType>;
  using BoundingBox3D = OrthoTree::BoundingBoxND<3, BaseGeometryType>;
  using Ray2D = OrthoTree::RayND<2, BaseGeometryType>;
  using Ray3D = OrthoTree::RayND<3, BaseGeometryType>;
  using Plane2D = OrthoTree::PlaneND<2, BaseGeometryType>;
  using Plane3D = OrthoTree::PlaneND<3, BaseGeometryType>;

  template<dim_t DIMENSION_NO, typename TScalar = BaseGeometryType>
  using GeneralGeometryAdapterND = GeneralGeometryAdapterTemplate<
    DIMENSION_NO,
    OrthoTree::VectorND<DIMENSION_NO, TScalar>,
    OrthoTree::BoundingBoxND<DIMENSION_NO, TScalar>,
    OrthoTree::RayND<DIMENSION_NO, TScalar>,
    OrthoTree::PlaneND<DIMENSION_NO, TScalar>,
    TScalar>;

  namespace detail
  {
    template<typename TAdapter>
    concept HasFloatGeometryAdapterOps =
      requires(
        typename TAdapter::Vector& v,
        typename TAdapter::Vector const& cv,
        typename TAdapter::Box& b,
        typename TAdapter::Box const& cb,
        typename TAdapter::FloatScalar s,
        bool flag) {
        typename TAdapter::RayHitTester;
        { TAdapter::MakePoint() } -> std::same_as<typename TAdapter::Vector>;
        { TAdapter::MakePointFilled(s) } -> std::same_as<typename TAdapter::Vector>;
        { TAdapter::MakeBox() } -> std::same_as<typename TAdapter::Box>;
        { TAdapter::MakeBox(cv, cv) } -> std::same_as<typename TAdapter::Box>;
        { TAdapter::MakeBoxInverted() } -> std::same_as<typename TAdapter::Box>;
        { TAdapter::Add(cv, cv) } -> std::same_as<typename TAdapter::Vector>;
        { TAdapter::Subtract(cv, cv) } -> std::same_as<typename TAdapter::Vector>;
        { TAdapter::Multiply(cv, s) } -> std::same_as<typename TAdapter::Vector>;
        { TAdapter::MovePoint(v, cv) } -> std::same_as<void>;
        { TAdapter::MoveBox(b, cv) } -> std::same_as<void>;
        { TAdapter::UniteBoxes(b, cb) } -> std::same_as<void>;
        { TAdapter::UniteBoxWithPoint(b, cv) } -> std::same_as<void>;
        { TAdapter::AreBoxesEqualExact(cb, cb) } -> std::convertible_to<bool>;
        { TAdapter::AreBoxesEqual(cb, cb, s) } -> std::convertible_to<bool>;
        { TAdapter::GetBoxMinPoint(cb) } -> std::convertible_to<typename TAdapter::Vector>;
        { TAdapter::GetBoxCenter(cb) } -> std::same_as<typename TAdapter::Vector>;
        { TAdapter::GetBoxSize(cb) } -> std::same_as<typename TAdapter::Vector>;
        { TAdapter::GetBoxExtentSum(cb) } -> std::convertible_to<typename TAdapter::FloatScalar>;
        { TAdapter::GetBoxVolume(cb) } -> std::convertible_to<typename TAdapter::FloatScalar>;
        { TAdapter::GetBoxSurfaceArea(cb) } -> std::convertible_to<typename TAdapter::FloatScalar>;
        { TAdapter::DoesBoxContainPoint(cv, cv, cv, s) } -> std::convertible_to<bool>;
        { TAdapter::DoesBoxContainBox(s, s, s, s, s) } -> std::convertible_to<bool>;
        { TAdapter::DoesBoxContainBox(cb, cb, s) } -> std::convertible_to<bool>;
        { TAdapter::DoesBoxContainBox(cb, cv, cv, s) } -> std::convertible_to<bool>;
        { TAdapter::AreBoxesOverlappingByMinPoint(cv, cv, cv, cv, s) } -> std::convertible_to<bool>;
        { TAdapter::AreBoxesOverlappingWithTolerance(cb, cb, s) } -> std::convertible_to<bool>;
        { TAdapter::AreBoxesWithinDistance(cb, cb, s) } -> std::convertible_to<bool>;
        { TAdapter::IsPointWithinBoxDistance(cv, cb, s) } -> std::convertible_to<bool>;
        { TAdapter::InflateBoxForRounding(cb) } -> std::same_as<typename TAdapter::Box>;
        { TAdapter::GetBoxPlaneRelation(cv, cv, s, cv, s) } -> std::convertible_to<PlaneRelation>;
        { TAdapter::GetBoxPlaneRelation(cb, s, cv, s) } -> std::convertible_to<PlaneRelation>;
        { TAdapter::GetBoxWallDistance(cv, cv, cv, flag) } -> std::convertible_to<typename TAdapter::FloatScalar>;
        { TAdapter::RayHitTester::Make(cv, cv, s, s) };
      };

    template<typename TGeometryAdapter>
    inline constexpr bool CanUseAsFloatGeometryAdapterV =
      std::is_floating_point_v<typename TGeometryAdapter::Scalar> &&
      std::is_same_v<typename TGeometryAdapter::Scalar, typename TGeometryAdapter::FloatScalar> &&
      std::is_default_constructible_v<typename TGeometryAdapter::Vector> &&
      std::is_default_constructible_v<typename TGeometryAdapter::Box> &&
      std::is_copy_constructible_v<typename TGeometryAdapter::Vector> &&
      std::is_copy_assignable_v<typename TGeometryAdapter::Vector> &&
      std::is_copy_constructible_v<typename TGeometryAdapter::Box> &&
      std::is_copy_assignable_v<typename TGeometryAdapter::Box> &&
      std::is_trivially_copyable_v<typename TGeometryAdapter::Vector> &&
      std::is_trivially_copyable_v<typename TGeometryAdapter::Box> &&
      HasFloatGeometryAdapterOps<TGeometryAdapter>;

    template<typename TGeometryAdapter>
    struct FloatGeometryAdapterResolver
    {
      using Type = std::conditional_t<
        CanUseAsFloatGeometryAdapterV<TGeometryAdapter>,
        TGeometryAdapter,
        GeneralGeometryAdapterND<TGeometryAdapter::DIMENSION_NO, typename TGeometryAdapter::FloatScalar>>;
    };

    template<typename TGeometryAdapter>
      requires requires { typename TGeometryAdapter::FloatGeometryAdapter; }
    struct FloatGeometryAdapterResolver<TGeometryAdapter>
    {
      using Type = typename TGeometryAdapter::FloatGeometryAdapter;
    };
  } // namespace detail

  template<typename TGeometryAdapter>
  using FloatGeometryAdapterOf = typename detail::FloatGeometryAdapterResolver<TGeometryAdapter>::Type;

  namespace detail
  {
    template<typename ToGA, typename FromGA>
    constexpr decltype(auto) ConvertPoint(typename FromGA::Vector const& point) noexcept
    {
      if constexpr (std::is_same_v<ToGA, FromGA>)
      {
        return (point);
      }
      else
      {
        using ToScalar = typename ToGA::Scalar;
        auto out = ToGA::MakePoint();
        detail::static_for<ToGA::DIMENSION_NO>([&](dim_t d) noexcept {
          ToGA::SetPointC(out, d, static_cast<ToScalar>(FromGA::GetPointC(point, d)));
        });
        return out;
      }
    }

    template<typename ToGA, typename FromGA>
    constexpr decltype(auto) ConvertBox(typename FromGA::Box const& box) noexcept
    {
      if constexpr (std::is_same_v<ToGA, FromGA>)
      {
        return (box);
      }
      else
      {
        using ToScalar = typename ToGA::Scalar;
        auto out = ToGA::MakeBox();
        detail::static_for<ToGA::DIMENSION_NO>([&](dim_t d) noexcept {
          ToGA::SetBoxMinC(out, d, static_cast<ToScalar>(FromGA::GetBoxMinC(box, d)));
          ToGA::SetBoxMaxC(out, d, static_cast<ToScalar>(FromGA::GetBoxMaxC(box, d)));
        });
        return out;
      }
    }

    template<typename ToGA, typename FromGA>
    constexpr typename ToGA::Box ConvertPointToBox(typename FromGA::Vector const& point) noexcept
    {
      using ToScalar = typename ToGA::Scalar;
      auto out = ToGA::MakeBox();
      detail::static_for<ToGA::DIMENSION_NO>([&](dim_t d) noexcept {
        auto const v = static_cast<ToScalar>(FromGA::GetPointC(point, d));
        ToGA::SetBoxMinC(out, d, v);
        ToGA::SetBoxMaxC(out, d, v);
      });
      return out;
    }

    template<typename ToGA, typename FromGA, typename TEntityGeometry>
    constexpr typename ToGA::Box ConvertEntityToBox(TEntityGeometry const& entityGeometry) noexcept
    {
      using EntityGeometry = std::remove_cvref_t<TEntityGeometry>;
      if constexpr (std::is_same_v<EntityGeometry, typename FromGA::Vector>)
        return ConvertPointToBox<ToGA, FromGA>(entityGeometry);
      else if constexpr (std::is_same_v<EntityGeometry, typename FromGA::Box>)
        return ConvertBox<ToGA, FromGA>(entityGeometry);
      else
        static_assert(sizeof(EntityGeometry) == 0, "Unsupported entity geometry type!");
    }

    template<typename ToGA, typename FromGA, typename TGeom>
    constexpr void UniteInBox(typename ToGA::Box& box, TGeom const& geom) noexcept
    {
      using Geom = std::remove_cvref_t<TGeom>;
      using ToScalar = typename ToGA::Scalar;
      if constexpr (std::is_same_v<Geom, typename ToGA::Box>)
      {
        ToGA::UniteBoxes(box, geom);
      }
      else if constexpr (std::is_same_v<Geom, typename ToGA::Vector>)
      {
        ToGA::UniteBoxWithPoint(box, geom);
      }
      else if constexpr (std::is_same_v<Geom, typename FromGA::Box>)
      {
        detail::static_for<ToGA::DIMENSION_NO>([&](dim_t d) noexcept {
          ToGA::SetBoxMinC(box, d, std::min(ToGA::GetBoxMinC(box, d), static_cast<ToScalar>(FromGA::GetBoxMinC(geom, d))));
          ToGA::SetBoxMaxC(box, d, std::max(ToGA::GetBoxMaxC(box, d), static_cast<ToScalar>(FromGA::GetBoxMaxC(geom, d))));
        });
      }
      else if constexpr (std::is_same_v<Geom, typename FromGA::Vector>)
      {
        detail::static_for<ToGA::DIMENSION_NO>([&](dim_t d) noexcept {
          auto const v = static_cast<ToScalar>(FromGA::GetPointC(geom, d));
          ToGA::SetBoxMinC(box, d, std::min(ToGA::GetBoxMinC(box, d), v));
          ToGA::SetBoxMaxC(box, d, std::max(ToGA::GetBoxMaxC(box, d), v));
        });
      }
      else
      {
        static_assert(sizeof(Geom) == 0, "Unsupported geometry type for UniteInBox!");
      }
    }
  } // namespace detail
} // namespace OrthoTree
