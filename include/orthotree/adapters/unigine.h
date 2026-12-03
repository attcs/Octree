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

// UNIGINE Engine adapter. Tree aliases are exported into Unigine::Math.
// Points: vec2, dvec2, ivec2, vec3, ivec3, Vec3. Boxes: BoundBox, WorldBoundBox; BoundBoxND for 2D and integer types.
// PlaneND::distance = dot(normal, point on plane), i.e. -w of a vec4 plane.
// Include overrides: ORTHOTREE_UNIGINE_MATHLIB_INCLUDE, ORTHOTREE_UNIGINE_BOUNDS_INCLUDE.
// UNIGINE_DUMMY_TYPES: stand-in types for testing without the SDK.

#include "../octree.h"
#include "general.h"

#include <cmath>
#include <limits>
#include <type_traits>
#include <unordered_map>
#include <utility>

#ifdef UNIGINE_DUMMY_TYPES

namespace Unigine
{
  namespace Math
  {
    // Used API subset: zero-initialized default, per-component constructor, operator[](int)
    template<typename TScalar, int DIMENSION_NO>
    struct DummyVector
    {
      TScalar v[DIMENSION_NO] = {};

      constexpr DummyVector() noexcept = default;

      template<typename... TArgs>
        requires(sizeof...(TArgs) == DIMENSION_NO && (std::is_arithmetic_v<TArgs> && ...))
      constexpr DummyVector(TArgs... args) noexcept
      : v{ static_cast<TScalar>(args)... }
      {}

      constexpr TScalar& operator[](int i) noexcept { return v[i]; }
      constexpr TScalar operator[](int i) const noexcept { return v[i]; }
    };

    using vec2 = DummyVector<float, 2>;
    using dvec2 = DummyVector<double, 2>;
    using ivec2 = DummyVector<int, 2>;
    using vec3 = DummyVector<float, 3>;
    using vec4 = DummyVector<float, 4>;
    using dvec3 = DummyVector<double, 3>;
    using dvec4 = DummyVector<double, 4>;
    using ivec3 = DummyVector<int, 3>;
    using ivec4 = DummyVector<int, 4>;

#ifdef UNIGINE_DOUBLE
    using Scalar = double;
    using Vec3 = dvec3;
#else
    using Scalar = float;
    using Vec3 = vec3;
#endif
  } // namespace Math

  template<typename TVector>
  struct DummyBoundBox
  {
    // Invalid by default, as in UNIGINE
    static constexpr float INF = std::numeric_limits<float>::infinity();
    TVector minimum = TVector(INF, INF, INF);
    TVector maximum = TVector(-INF, -INF, -INF);

    constexpr DummyBoundBox() noexcept = default;
    constexpr DummyBoundBox(TVector const& minimum_, TVector const& maximum_) noexcept
    : minimum(minimum_)
    , maximum(maximum_)
    {}
  };

  using BoundBox = DummyBoundBox<Math::vec3>;
  using WorldBoundBox = DummyBoundBox<Math::Vec3>;
} // namespace Unigine

#else // UNIGINE_DUMMY_TYPES

#ifndef ORTHOTREE_UNIGINE_MATHLIB_INCLUDE
#define ORTHOTREE_UNIGINE_MATHLIB_INCLUDE <UnigineMathLib.h>
#endif

#ifndef ORTHOTREE_UNIGINE_BOUNDS_INCLUDE
#define ORTHOTREE_UNIGINE_BOUNDS_INCLUDE <UnigineMathLibBounds.h>
#endif

#include ORTHOTREE_UNIGINE_MATHLIB_INCLUDE
#include ORTHOTREE_UNIGINE_BOUNDS_INCLUDE

#endif // UNIGINE_DUMMY_TYPES


namespace OrthoTree
{
  namespace UnigineAdapter
  {
    template<typename TVector>
    using ScalarOf = std::remove_cvref_t<decltype(std::declval<TVector const&>()[0])>;

    template<typename TVector>
    using FloatScalarOf = std::conditional_t<std::is_floating_point_v<ScalarOf<TVector>>, ScalarOf<TVector>, float>;


    // Types missing from the UNIGINE math library

    // Same fields as Unigine::BoundBox
    template<typename TVector>
    struct BoundBoxND
    {
      TVector minimum;
      TVector maximum;
    };

    template<typename TVector>
    struct RayND
    {
      TVector point;
      TVector direction; // should be normalized
    };

    template<typename TVector>
    struct PlaneND
    {
      TVector normal; // should be normalized
      ScalarOf<TVector> distance; // dot(normal, point on plane)
    };

    using BoundBox2d = BoundBoxND<Unigine::Math::dvec2>;
    using BoundBox3d = BoundBoxND<Unigine::Math::dvec3>;
    using BoundBox4d = BoundBoxND<Unigine::Math::dvec4>;

    using BoundBox2f = BoundBoxND<Unigine::Math::vec2>;
    using BoundBox3f = BoundBoxND<Unigine::Math::vec3>;
    using BoundBox4f = BoundBoxND<Unigine::Math::vec4>;

    using Ray2d = RayND<Unigine::Math::dvec2>;
    using Ray3d = RayND<Unigine::Math::dvec3>;
    using Ray4d = RayND<Unigine::Math::dvec4>;

    using Ray2f = RayND<Unigine::Math::vec2>;
    using Ray3f = RayND<Unigine::Math::vec3>;
    using Ray4f = RayND<Unigine::Math::vec4>;

    using Plane2d = PlaneND<Unigine::Math::dvec2>;
    using Plane3d = PlaneND<Unigine::Math::dvec3>;
    using Plane4d = PlaneND<Unigine::Math::dvec4>;

    using Plane2f = PlaneND<Unigine::Math::vec2>;
    using Plane3f = PlaneND<Unigine::Math::vec3>;
    using Plane4f = PlaneND<Unigine::Math::vec4>;

    // TVector: operator[](int); TBox: `minimum` and `maximum` fields
    template<dim_t DIMENSION_NO_, typename TVector, typename TBox, typename TRay = RayND<TVector>, typename TPlane = PlaneND<TVector>>
    struct UnigineBaseGeometryAdapter
    {
      using Scalar = ScalarOf<TVector>;
      using FloatScalar = FloatScalarOf<TVector>;
      using Vector = TVector;
      using Box = TBox;
      using Ray = TRay;
      using Plane = TPlane;

      static constexpr dim_t DIMENSION_NO = DIMENSION_NO_;
      static constexpr FloatScalar BASE_TOLERANCE = std::numeric_limits<FloatScalar>::epsilon() * FloatScalar(10);

      static constexpr Vector MakePoint() noexcept { return Vector{}; }
      static constexpr Box MakeBox() noexcept { return Box{}; }

      static constexpr Scalar GetPointC(Vector const& point, dim_t dimensionID) noexcept { return point[int(dimensionID)]; }
      static constexpr void SetPointC(Vector& point, dim_t dimensionID, Scalar value) noexcept { point[int(dimensionID)] = value; }

      static constexpr Scalar GetBoxMinC(Box const& box, dim_t dimensionID) noexcept { return GetPointC(box.minimum, dimensionID); }
      static constexpr Scalar GetBoxMaxC(Box const& box, dim_t dimensionID) noexcept { return GetPointC(box.maximum, dimensionID); }
      static constexpr void SetBoxMinC(Box& box, dim_t dimensionID, Scalar value) noexcept { SetPointC(box.minimum, dimensionID, value); }
      static constexpr void SetBoxMaxC(Box& box, dim_t dimensionID, Scalar value) noexcept { SetPointC(box.maximum, dimensionID, value); }

      static constexpr Vector const& GetRayDirection(Ray const& ray) noexcept { return ray.direction; }
      static constexpr Vector const& GetRayOrigin(Ray const& ray) noexcept { return ray.point; }

      static constexpr Vector const& GetPlaneNormal(Plane const& plane) noexcept { return plane.normal; }
      static constexpr Scalar GetPlaneOrigoDistance(Plane const& plane) noexcept { return plane.distance; }
    };

    template<dim_t DIMENSION_NO, typename TVector, typename TBox>
    using UnigineGeometryAdapter = GeneralGeometryAdapter<UnigineBaseGeometryAdapter<DIMENSION_NO, TVector, TBox>>;


    // Tree templates

    template<dim_t DIMENSION_NO, typename TVector, typename TBox>
    using UnigineOrthoTreePoint =
      OrthoTreeBase<PointEntitySpanAdapter<TVector>, UnigineGeometryAdapter<DIMENSION_NO, TVector, TBox>, PointConfiguration<>>;

    template<dim_t DIMENSION_NO, typename TVector, typename TBox, bool IS_LOOSE_TREE = true>
    using UnigineOrthoTreeBoundingBox =
      OrthoTreeBase<BoxEntitySpanAdapter<TBox>, UnigineGeometryAdapter<DIMENSION_NO, TVector, TBox>, BoxConfiguration<IS_LOOSE_TREE>>;

    template<dim_t DIMENSION_NO, typename TVector, typename TBox, typename TContainer = std::unordered_map<index_t, TVector>>
    using UnigineOrthoTreePointMap =
      OrthoTreeBase<PointEntityMapAdapter<TVector, TContainer>, UnigineGeometryAdapter<DIMENSION_NO, TVector, TBox>, PointConfiguration<>>;

    template<dim_t DIMENSION_NO, typename TVector, typename TBox, bool IS_LOOSE_TREE = true, typename TContainer = std::unordered_map<index_t, TBox>>
    using UnigineOrthoTreeBoundingBoxMap =
      OrthoTreeBase<BoxEntityMapAdapter<TBox, TContainer>, UnigineGeometryAdapter<DIMENSION_NO, TVector, TBox>, BoxConfiguration<IS_LOOSE_TREE>>;

  } // namespace UnigineAdapter
} // namespace OrthoTree


namespace Unigine
{
  namespace Math
  {
    // 2D and integer boxes

    using BoundBox2 = OrthoTree::UnigineAdapter::BoundBoxND<vec2>;
    using BoundBox2d = OrthoTree::UnigineAdapter::BoundBoxND<dvec2>;
    using BoundBox2i = OrthoTree::UnigineAdapter::BoundBoxND<ivec2>;
    using BoundBox3i = OrthoTree::UnigineAdapter::BoundBoxND<ivec3>;

    // Core types

    // 2D: vec2, dvec2, ivec2
    using QuadtreePoint = OrthoTree::UnigineAdapter::UnigineOrthoTreePoint<2, vec2, BoundBox2>;
    using QuadtreePointD = OrthoTree::UnigineAdapter::UnigineOrthoTreePoint<2, dvec2, BoundBox2d>;
    using QuadtreePointI = OrthoTree::UnigineAdapter::UnigineOrthoTreePoint<2, ivec2, BoundBox2i>;

    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxT = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBox<2, vec2, BoundBox2, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxDT = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBox<2, dvec2, BoundBox2d, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxIT = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBox<2, ivec2, BoundBox2i, IS_LOOSE_TREE>;

    using QuadtreeBox = QuadtreeBoxT<true>;
    using QuadtreeBoxD = QuadtreeBoxDT<true>;
    using QuadtreeBoxI = QuadtreeBoxIT<true>;

    // 3D: vec3 + BoundBox (local), Vec3 + WorldBoundBox (world), ivec3
    using OctreePoint = OrthoTree::UnigineAdapter::UnigineOrthoTreePoint<3, vec3, BoundBox>;
    using WorldOctreePoint = OrthoTree::UnigineAdapter::UnigineOrthoTreePoint<3, Vec3, WorldBoundBox>;
    using OctreePointI = OrthoTree::UnigineAdapter::UnigineOrthoTreePoint<3, ivec3, BoundBox3i>;

    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxT = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBox<3, vec3, BoundBox, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using WorldOctreeBoxT = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBox<3, Vec3, WorldBoundBox, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxIT = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBox<3, ivec3, BoundBox3i, IS_LOOSE_TREE>;

    using OctreeBox = OctreeBoxT<true>;
    using WorldOctreeBox = WorldOctreeBoxT<true>;
    using OctreeBoxI = OctreeBoxIT<true>;

    // Container types

    using QuadtreePointC = OrthoTree::OrthoTreeManaged<QuadtreePoint>;
    using QuadtreePointDC = OrthoTree::OrthoTreeManaged<QuadtreePointD>;
    using QuadtreePointIC = OrthoTree::OrthoTreeManaged<QuadtreePointI>;

    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxCT = OrthoTree::OrthoTreeManaged<QuadtreeBoxT<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxDCT = OrthoTree::OrthoTreeManaged<QuadtreeBoxDT<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxICT = OrthoTree::OrthoTreeManaged<QuadtreeBoxIT<IS_LOOSE_TREE>>;

    using QuadtreeBoxC = QuadtreeBoxCT<true>;
    using QuadtreeBoxDC = QuadtreeBoxDCT<true>;
    using QuadtreeBoxIC = QuadtreeBoxICT<true>;

    using OctreePointC = OrthoTree::OrthoTreeManaged<OctreePoint>;
    using WorldOctreePointC = OrthoTree::OrthoTreeManaged<WorldOctreePoint>;
    using OctreePointIC = OrthoTree::OrthoTreeManaged<OctreePointI>;

    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxCT = OrthoTree::OrthoTreeManaged<OctreeBoxT<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using WorldOctreeBoxCT = OrthoTree::OrthoTreeManaged<WorldOctreeBoxT<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxICT = OrthoTree::OrthoTreeManaged<OctreeBoxIT<IS_LOOSE_TREE>>;

    using OctreeBoxC = OctreeBoxCT<true>;
    using WorldOctreeBoxC = WorldOctreeBoxCT<true>;
    using OctreeBoxIC = OctreeBoxICT<true>;

    // Map types

    template<typename T>
    using OrthoTreeContainer = std::unordered_map<OrthoTree::index_t, T>;

    using QuadtreePointMap = OrthoTree::UnigineAdapter::UnigineOrthoTreePointMap<2, vec2, BoundBox2, OrthoTreeContainer<vec2>>;
    using QuadtreePointMapD = OrthoTree::UnigineAdapter::UnigineOrthoTreePointMap<2, dvec2, BoundBox2d, OrthoTreeContainer<dvec2>>;
    using QuadtreePointMapI = OrthoTree::UnigineAdapter::UnigineOrthoTreePointMap<2, ivec2, BoundBox2i, OrthoTreeContainer<ivec2>>;

    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMapT =
      OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBoxMap<2, vec2, BoundBox2, IS_LOOSE_TREE, OrthoTreeContainer<BoundBox2>>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMapDT =
      OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBoxMap<2, dvec2, BoundBox2d, IS_LOOSE_TREE, OrthoTreeContainer<BoundBox2d>>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMapIT =
      OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBoxMap<2, ivec2, BoundBox2i, IS_LOOSE_TREE, OrthoTreeContainer<BoundBox2i>>;

    using QuadtreeBoxMap = QuadtreeBoxMapT<true>;
    using QuadtreeBoxMapD = QuadtreeBoxMapDT<true>;
    using QuadtreeBoxMapI = QuadtreeBoxMapIT<true>;

    using OctreePointMap = OrthoTree::UnigineAdapter::UnigineOrthoTreePointMap<3, vec3, BoundBox, OrthoTreeContainer<vec3>>;
    using WorldOctreePointMap = OrthoTree::UnigineAdapter::UnigineOrthoTreePointMap<3, Vec3, WorldBoundBox, OrthoTreeContainer<Vec3>>;
    using OctreePointMapI = OrthoTree::UnigineAdapter::UnigineOrthoTreePointMap<3, ivec3, BoundBox3i, OrthoTreeContainer<ivec3>>;

    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMapT = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBoxMap<3, vec3, BoundBox, IS_LOOSE_TREE, OrthoTreeContainer<BoundBox>>;
    template<bool IS_LOOSE_TREE = true>
    using WorldOctreeBoxMapT =
      OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBoxMap<3, Vec3, WorldBoundBox, IS_LOOSE_TREE, OrthoTreeContainer<WorldBoundBox>>;
    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMapIT =
      OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBoxMap<3, ivec3, BoundBox3i, IS_LOOSE_TREE, OrthoTreeContainer<BoundBox3i>>;

    using OctreeBoxMap = OctreeBoxMapT<true>;
    using WorldOctreeBoxMap = WorldOctreeBoxMapT<true>;
    using OctreeBoxMapI = OctreeBoxMapIT<true>;

    // Map container types

    using QuadtreePointMapC = OrthoTree::OrthoTreeManaged<QuadtreePointMap>;
    using QuadtreePointMapDC = OrthoTree::OrthoTreeManaged<QuadtreePointMapD>;
    using QuadtreePointMapIC = OrthoTree::OrthoTreeManaged<QuadtreePointMapI>;

    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMapCT = OrthoTree::OrthoTreeManaged<QuadtreeBoxMapT<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMapDCT = OrthoTree::OrthoTreeManaged<QuadtreeBoxMapDT<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMapICT = OrthoTree::OrthoTreeManaged<QuadtreeBoxMapIT<IS_LOOSE_TREE>>;

    using QuadtreeBoxMapC = QuadtreeBoxMapCT<true>;
    using QuadtreeBoxMapDC = QuadtreeBoxMapDCT<true>;
    using QuadtreeBoxMapIC = QuadtreeBoxMapICT<true>;

    using OctreePointMapC = OrthoTree::OrthoTreeManaged<OctreePointMap>;
    using WorldOctreePointMapC = OrthoTree::OrthoTreeManaged<WorldOctreePointMap>;
    using OctreePointMapIC = OrthoTree::OrthoTreeManaged<OctreePointMapI>;

    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMapCT = OrthoTree::OrthoTreeManaged<OctreeBoxMapT<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using WorldOctreeBoxMapCT = OrthoTree::OrthoTreeManaged<WorldOctreeBoxMapT<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMapICT = OrthoTree::OrthoTreeManaged<OctreeBoxMapIT<IS_LOOSE_TREE>>;

    using OctreeBoxMapC = OctreeBoxMapCT<true>;
    using WorldOctreeBoxMapC = WorldOctreeBoxMapCT<true>;
    using OctreeBoxMapIC = OctreeBoxMapICT<true>;
  } // namespace Math
} // namespace Unigine
