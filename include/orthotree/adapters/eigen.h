#pragma once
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

#ifdef _MSC_VER
// Warning: std::optional + Eigen::AlignedBox: "structure was padded due to alignment specifier"
// Disable: This value will be immediately converted to another type, there is no alignment relevant instructions.
#pragma warning(push)
#pragma warning(disable : 4324)
#endif

#include "../adapters/general.h"

#include "../detail/common.h"

#include "../octree.h"


// Override the Eigen include if your Eigen installation is in a non-standard location.
// Example: -DORTHOTREE_EIGEN_INCLUDE="<my_vendor/Eigen/Geometry>"
#ifndef ORTHOTREE_EIGEN_INCLUDE
#define ORTHOTREE_EIGEN_INCLUDE <Eigen/Geometry>
#endif

#include ORTHOTREE_EIGEN_INCLUDE

namespace OrthoTree
{
  namespace EigenAdapter
  {
    using namespace Eigen;

    template<typename TScalar, int AmbientDim>
    struct EigenBaseGeometryAdapter
    {
      using Scalar = TScalar;
      using FloatScalar = std::conditional_t<std::is_floating_point_v<Scalar>, Scalar, float>;
      using Vector = Matrix<Scalar, AmbientDim, 1>;
      using Box = AlignedBox<Scalar, AmbientDim>;
      using Ray = ParametrizedLine<Scalar, AmbientDim>;
      using Plane = Hyperplane<Scalar, AmbientDim>;

      static constexpr dim_t DIMENSION_NO = AmbientDim;
      static constexpr FloatScalar BASE_TOLERANCE = std::numeric_limits<FloatScalar>::epsilon() * FloatScalar(10);

      static Vector MakePoint() noexcept { return Vector::Zero(); }
      static Box MakeBox() noexcept { return Box(Vector::Zero(), Vector::Zero()); }

      static constexpr Scalar GetPointC(Vector const& point, dim_t dimensionID) noexcept { return point(dimensionID); }
      static constexpr void SetPointC(Vector& point, dim_t dimensionID, Scalar value) noexcept { point(dimensionID) = value; }

      static constexpr Scalar GetBoxMinC(Box const& box, dim_t dimensionID) noexcept { return box.min()(dimensionID); }
      static constexpr Scalar GetBoxMaxC(Box const& box, dim_t dimensionID) noexcept { return box.max()(dimensionID); }
      static constexpr void SetBoxMinC(Box& box, dim_t dimensionID, Scalar value) noexcept { box.min()(dimensionID) = value; }
      static constexpr void SetBoxMaxC(Box& box, dim_t dimensionID, Scalar value) noexcept { box.max()(dimensionID) = value; }

      static constexpr Vector const& GetRayDirection(Ray const& ray) noexcept { return ray.direction(); }
      static constexpr Vector const& GetRayOrigin(Ray const& ray) noexcept { return ray.origin(); }

      static constexpr Vector GetPlaneNormal(Plane const& plane) noexcept { return plane.normal(); }
      static constexpr Scalar GetPlaneOrigoDistance(Plane const& plane) noexcept { return -plane.offset(); }
    };

    template<typename TScalar, int AmbientDim>
    struct EigenGeometryAdapter
      : GeneralGeometryAdapter<EigenBaseGeometryAdapter<TScalar, AmbientDim>, EigenGeometryAdapter<TScalar, AmbientDim>>
    {
      using Base = EigenBaseGeometryAdapter<TScalar, AmbientDim>;

      using Scalar = Base::Scalar;
      using FloatScalar = Base::FloatScalar;
      using Vector = Base::Vector;
      using Box = Base::Box;
      using Ray = Base::Ray;
      using Plane = Base::Plane;

      static_assert(BaseGeometryAdapterConcept<Base, AmbientDim, Vector, Box, Ray, Plane, Scalar, FloatScalar>);

      static constexpr Scalar Size2(Vector const& v) noexcept { return v.squaredNorm(); }

      static constexpr FloatScalar Size(Vector const& v) noexcept
      {
        if constexpr (std::is_same_v<Scalar, FloatScalar>)
          return v.norm();
        else
          return v.template cast<FloatScalar>().norm();
      }

      static constexpr Vector Add(Vector const& v1, Vector const& v2) noexcept { return v1 + v2; }

      static constexpr Vector Subtract(Vector const& v1, Vector const& v2) noexcept { return v1 - v2; }

      static constexpr Vector Multiply(Vector const& v, FloatScalar scalarFactor) noexcept
      {
        if constexpr (std::is_same_v<Scalar, FloatScalar>)
          return v * scalarFactor;
        else
          return (v.template cast<FloatScalar>() * scalarFactor).template cast<Scalar>();
      }

      static constexpr Scalar Dot(Vector const& v1, Vector const& v2) noexcept { return v1.dot(v2); }

      static constexpr FloatScalar Distance(Vector const& v1, Vector const& v2) noexcept { return Size(v1 - v2); }

      static constexpr Scalar Distance2(Vector const& v1, Vector const& v2) noexcept { return Size2(v1 - v2); }

      static constexpr bool ArePointsEqual(Vector const& v1, Vector const& v2, FloatScalar tolerance) noexcept
      {
        if (!(tolerance >= FloatScalar(0)))
          return false;

        return static_cast<FloatScalar>(Distance2(v1, v2)) <= tolerance * tolerance;
      }

      static bool AreBoxesEqual(Box const& boxL, Box const& boxR, FloatScalar tolerance) noexcept
      {
        return ((boxL.min().template cast<FloatScalar>() - boxR.min().template cast<FloatScalar>()).cwiseAbs().array() <= tolerance).all() &&
               ((boxL.max().template cast<FloatScalar>() - boxR.max().template cast<FloatScalar>()).cwiseAbs().array() <= tolerance).all();
      }

      static constexpr bool IsNormalizedVector(Vector const& normal) noexcept
      {
        return std::abs(static_cast<FloatScalar>(Size2(normal)) - FloatScalar(1)) < FloatScalar(0.000001);
      }

      static Box GetBoxOfPoints(std::span<Vector const> const& points) noexcept
      {
        auto ext = points.size() == 0 ? Box{} : Box(points[0]);
        for (auto const& point : points)
          ext.extend(point);

        return ext;
      }

      static Box GetBoxOfBoxes(std::span<Box const> const& extents) noexcept
      {
        auto ext = extents.size() == 0 ? Box{} : extents[0];
        for (auto const& extent : extents)
          ext.extend(extent);

        return ext;
      }

      static void MoveBox(Box& box, Vector const& moveVector) noexcept { box.translate(moveVector); }

      // Get point-Hyperplane relation (Plane equation: dotProduct(planeNormal, point) = distanceOfOrigo)
      static constexpr PlaneRelation GetPointPlaneRelation(Vector const& point, Scalar distanceOfOrigo, Vector const& planeNormal, FloatScalar tolerance) noexcept
      {
        assert(IsNormalizedVector(planeNormal));

        auto const pointProjected = Dot(planeNormal, point);

        if (pointProjected < distanceOfOrigo - tolerance)
          return PlaneRelation::Negative;

        if (pointProjected > distanceOfOrigo + tolerance)
          return PlaneRelation::Positive;

        return PlaneRelation::Hit;
      }
    };

  } // namespace EigenAdapter
} // namespace OrthoTree


namespace Eigen
{
  using namespace OrthoTree::EigenAdapter;

  // Basic OrthoTree types
  template<typename TScalar, int AmbientDim>
  using EigenOrthoTreePointSpan =
    OrthoTree::OrthoTreeBase<OrthoTree::PointEntitySpanAdapter<Matrix<TScalar, AmbientDim, 1>>, EigenGeometryAdapter<TScalar, AmbientDim>, OrthoTree::PointConfiguration<>>;

  template<typename TScalar, int AmbientDim, bool IS_LOOSE_TREE = true>
  using EigenOrthoTreeBoxSpan =
    OrthoTree::OrthoTreeBase<OrthoTree::BoxEntitySpanAdapter<AlignedBox<TScalar, AmbientDim>>, EigenGeometryAdapter<TScalar, AmbientDim>, OrthoTree::BoxConfiguration<IS_LOOSE_TREE>>;

  template<typename TScalar, int AmbientDim, typename TContainer = std::unordered_map<OrthoTree::index_t, Matrix<TScalar, AmbientDim, 1>>>
  using EigenOrthoTreePointMap =
    OrthoTree::OrthoTreeBase<OrthoTree::PointEntityMapAdapter<Matrix<TScalar, AmbientDim, 1>, TContainer>, EigenGeometryAdapter<TScalar, AmbientDim>, OrthoTree::PointConfiguration<>>;

  template<typename TScalar, int AmbientDim, bool IS_LOOSE_TREE = true, typename TContainer = std::unordered_map<OrthoTree::index_t, AlignedBox<TScalar, AmbientDim>>>
  using EigenOrthoTreeBoxMap = OrthoTree::OrthoTreeBase<
    OrthoTree::BoxEntityMapAdapter<AlignedBox<TScalar, AmbientDim>, TContainer>,
    EigenGeometryAdapter<TScalar, AmbientDim>,
    OrthoTree::BoxConfiguration<IS_LOOSE_TREE>>;


  template<typename TScalar, int AmbientDim>
  using OrthoTreeManagedPoint = OrthoTree::OrthoTreeManaged<EigenOrthoTreePointSpan<TScalar, AmbientDim>>;

  template<typename TScalar, int AmbientDim, bool IS_LOOSE_TREE = true>
  using OrthoTreeManagedBox = OrthoTree::OrthoTreeManaged<EigenOrthoTreeBoxSpan<TScalar, AmbientDim, IS_LOOSE_TREE>>;

  template<typename TScalar, int AmbientDim, bool IS_LOOSE_TREE = true, typename TContainer = std::unordered_map<OrthoTree::index_t, Matrix<TScalar, AmbientDim, 1>>>
  using OrthoTreeManagedPointMap = OrthoTree::OrthoTreeManaged<EigenOrthoTreePointMap<TScalar, AmbientDim, TContainer>>;

  template<typename TScalar, int AmbientDim, bool IS_LOOSE_TREE = true, typename TContainer = std::unordered_map<OrthoTree::index_t, AlignedBox<TScalar, AmbientDim>>>
  using OrthoTreeManagedBoxMap = OrthoTree::OrthoTreeManaged<EigenOrthoTreeBoxMap<TScalar, AmbientDim, IS_LOOSE_TREE, TContainer>>;

  // Non-owning types
  using QuadtreePoint2f = EigenOrthoTreePointSpan<float, 2>;

  using QuadtreePoint2d = EigenOrthoTreePointSpan<double, 2>;

  using OctreePoint3f = EigenOrthoTreePointSpan<float, 3>;

  using OctreePoint3d = EigenOrthoTreePointSpan<double, 3>;

  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBox2fs = EigenOrthoTreeBoxSpan<float, 2, IS_LOOSE_TREE>;
  using QuadtreeBox2f = QuadtreeBox2fs<true>;

  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBox2ds = EigenOrthoTreeBoxSpan<double, 2, IS_LOOSE_TREE>;
  using QuadtreeBox2d = QuadtreeBox2ds<true>;

  template<bool IS_LOOSE_TREE = true>
  using OctreeBox3fs = EigenOrthoTreeBoxSpan<float, 3, IS_LOOSE_TREE>;
  using OctreeBox3f = OctreeBox3fs<true>;

  template<bool IS_LOOSE_TREE = true>
  using OctreeBox3ds = EigenOrthoTreeBoxSpan<double, 3, IS_LOOSE_TREE>;
  using OctreeBox3d = OctreeBox3ds<true>;

  // Container types
  using QuadtreePointM2f = OrthoTreeManagedPoint<float, 2>;
  using QuadtreePointMd2f = QuadtreePointM2f;

  using QuadtreePointM2d = OrthoTreeManagedPoint<double, 2>;

  using OctreePointM3f = OrthoTreeManagedPoint<float, 3>;

  using OctreePointM3d = OrthoTreeManagedPoint<double, 3>;

  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBoxM2fs = OrthoTreeManagedBox<float, 2, IS_LOOSE_TREE>;
  using QuadtreeBoxM2f = QuadtreeBoxM2fs<true>;

  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBoxM2ds = OrthoTreeManagedBox<double, 2, IS_LOOSE_TREE>;
  using QuadtreeBoxM2d = QuadtreeBoxM2ds<true>;

  template<bool IS_LOOSE_TREE = true>
  using OctreeBoxM3fs = OrthoTreeManagedBox<float, 3, IS_LOOSE_TREE>;
  using OctreeBoxM3f = OctreeBoxM3fs<true>;

  template<bool IS_LOOSE_TREE = true>
  using OctreeBoxM3ds = OrthoTreeManagedBox<double, 3, IS_LOOSE_TREE>;
  using OctreeBoxM3d = OctreeBoxM3ds<true>;


  // Map types

  // Non-owning types
  using QuadtreePointMap2f = EigenOrthoTreePointMap<float, 2>;

  using QuadtreePointMap2d = EigenOrthoTreePointMap<double, 2>;

  using OctreePointMap3f = EigenOrthoTreePointMap<float, 3>;

  using OctreePointMap3d = EigenOrthoTreePointMap<double, 3>;

  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBox2Mapfs = EigenOrthoTreeBoxMap<float, 2, IS_LOOSE_TREE>;
  using QuadtreeBox2Mapf = QuadtreeBox2Mapfs<true>;

  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBox2Mapds = EigenOrthoTreeBoxMap<double, 2, IS_LOOSE_TREE>;
  using QuadtreeBox2Mapd = QuadtreeBox2Mapds<true>;

  template<bool IS_LOOSE_TREE = true>
  using OctreeBox3Mapfs = EigenOrthoTreeBoxMap<float, 3, IS_LOOSE_TREE>;
  using OctreeBox3Mapf = OctreeBox3Mapfs<true>;

  template<bool IS_LOOSE_TREE = true>
  using OctreeBox3Mapds = EigenOrthoTreeBoxMap<double, 3, IS_LOOSE_TREE>;
  using OctreeBox3Mapd = OctreeBox3Mapds<true>;

  // Container types
  using QuadtreePointManagedMap2f = OrthoTreeManagedPointMap<float, 2>;

  using QuadtreePointManagedMap2d = OrthoTreeManagedPointMap<double, 2>;

  using OctreePointManagedMap3f = OrthoTreeManagedPointMap<float, 3>;

  using OctreePointManagedMap3d = OrthoTreeManagedPointMap<double, 3>;

  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBoxManagedMap2fs = OrthoTreeManagedBoxMap<float, 2, IS_LOOSE_TREE>;
  using QuadtreeBoxManagedMap2f = QuadtreeBoxManagedMap2fs<true>;

  template<bool IS_LOOSE_TREE = true>
  using QuadtreeBoxManagedMap2ds = OrthoTreeManagedBoxMap<double, 2, IS_LOOSE_TREE>;
  using QuadtreeBoxManagedMap2d = QuadtreeBoxManagedMap2ds<true>;

  template<bool IS_LOOSE_TREE = true>
  using OctreeBoxManagedMap3fs = OrthoTreeManagedBoxMap<float, 3, IS_LOOSE_TREE>;
  using OctreeBoxManagedMap3f = OctreeBoxManagedMap3fs<true>;

  template<bool IS_LOOSE_TREE = true>
  using OctreeBoxManagedMap3ds = OrthoTreeManagedBoxMap<double, 3, IS_LOOSE_TREE>;
  using OctreeBoxManagedMap3d = OctreeBoxManagedMap3ds<true>;
} // namespace Eigen

#ifdef _MSC_VER
#pragma warning(pop)
#endif
