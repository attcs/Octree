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
// Points: vec2, dvec2, ivec2, vec3, dvec3, ivec3, Vec3. Boxes: BoundBox, WorldBoundBox; BoundBoxND for 2D, double and integer types.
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
    using dvec3 = DummyVector<double, 3>;
    using ivec3 = DummyVector<int, 3>;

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

    // Helper types of the 2D and integer trees, and of the ray/plane queries.
    // Suffix: f - float (vec*), d - double (dvec*), i - int (ivec*)

    using BoundBox2f = BoundBoxND<Unigine::Math::vec2>;
    using BoundBox2d = BoundBoxND<Unigine::Math::dvec2>;
    using BoundBox2i = BoundBoxND<Unigine::Math::ivec2>;
    using BoundBox3f = BoundBoxND<Unigine::Math::vec3>;
    using BoundBox3d = BoundBoxND<Unigine::Math::dvec3>;
    using BoundBox3i = BoundBoxND<Unigine::Math::ivec3>;

    using Ray2f = RayND<Unigine::Math::vec2>;
    using Ray2d = RayND<Unigine::Math::dvec2>;
    using Ray2i = RayND<Unigine::Math::ivec2>;
    using Ray3f = RayND<Unigine::Math::vec3>;
    using Ray3d = RayND<Unigine::Math::dvec3>;
    using Ray3i = RayND<Unigine::Math::ivec3>;

    using Plane2f = PlaneND<Unigine::Math::vec2>;
    using Plane2d = PlaneND<Unigine::Math::dvec2>;
    using Plane2i = PlaneND<Unigine::Math::ivec2>;
    using Plane3f = PlaneND<Unigine::Math::vec3>;
    using Plane3d = PlaneND<Unigine::Math::dvec3>;
    using Plane3i = PlaneND<Unigine::Math::ivec3>;

    // Precision follows UNIGINE_DOUBLE, as Vec3 and WorldBoundBox
    using WorldRay = RayND<Unigine::Math::Vec3>;
    using WorldPlane = PlaneND<Unigine::Math::Vec3>;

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
      static constexpr Box MakeBox() noexcept { return Box{ MakePoint(), MakePoint() }; }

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


// Tree aliases in Unigine::Math, named <tree><entity>[Map][M][D|I][s]:
// * tree: Quadtree (2D), Octree (3D, local: vec3 + Unigine::BoundBox), WorldOctree (3D, world: Vec3 + Unigine::WorldBoundBox)
// * entity: Point, Box
// * Map: entities are stored in std::unordered_map
// * M: Managed, the tree owns the entities (OrthoTree::OrthoTreeManaged)
// * D: double (dvec*), I: int (ivec*); float (vec*) otherwise
// * s: template on IS_LOOSE_TREE (true by default); the non-template alias is the loose tree
// The query helper types (BoundBox*, Ray*, Plane*, WorldRay, WorldPlane) are exported as well.
namespace Unigine
{
  namespace Math
  {
    // Helper types

    using OrthoTree::UnigineAdapter::BoundBox2d;
    using OrthoTree::UnigineAdapter::BoundBox2f;
    using OrthoTree::UnigineAdapter::BoundBox2i;
    using OrthoTree::UnigineAdapter::BoundBox3d;
    using OrthoTree::UnigineAdapter::BoundBox3f;
    using OrthoTree::UnigineAdapter::BoundBox3i;

    using OrthoTree::UnigineAdapter::Ray2d;
    using OrthoTree::UnigineAdapter::Ray2f;
    using OrthoTree::UnigineAdapter::Ray2i;
    using OrthoTree::UnigineAdapter::Ray3d;
    using OrthoTree::UnigineAdapter::Ray3f;
    using OrthoTree::UnigineAdapter::Ray3i;

    using OrthoTree::UnigineAdapter::Plane2d;
    using OrthoTree::UnigineAdapter::Plane2f;
    using OrthoTree::UnigineAdapter::Plane2i;
    using OrthoTree::UnigineAdapter::Plane3d;
    using OrthoTree::UnigineAdapter::Plane3f;
    using OrthoTree::UnigineAdapter::Plane3i;

    using OrthoTree::UnigineAdapter::WorldPlane;
    using OrthoTree::UnigineAdapter::WorldRay;

    // Core types

    // 2D: vec2, dvec2, ivec2
    using QuadtreePoint = OrthoTree::UnigineAdapter::UnigineOrthoTreePoint<2, vec2, BoundBox2f>;
    using QuadtreePointD = OrthoTree::UnigineAdapter::UnigineOrthoTreePoint<2, dvec2, BoundBox2d>;
    using QuadtreePointI = OrthoTree::UnigineAdapter::UnigineOrthoTreePoint<2, ivec2, BoundBox2i>;

    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBox<2, vec2, BoundBox2f, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxDs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBox<2, dvec2, BoundBox2d, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxIs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBox<2, ivec2, BoundBox2i, IS_LOOSE_TREE>;

    using QuadtreeBox = QuadtreeBoxs<true>;
    using QuadtreeBoxD = QuadtreeBoxDs<true>;
    using QuadtreeBoxI = QuadtreeBoxIs<true>;

    // 3D: vec3 + BoundBox (local), Vec3 + WorldBoundBox (world), dvec3, ivec3
    using OctreePoint = OrthoTree::UnigineAdapter::UnigineOrthoTreePoint<3, vec3, Unigine::BoundBox>;
    using OctreePointD = OrthoTree::UnigineAdapter::UnigineOrthoTreePoint<3, dvec3, BoundBox3d>;
    using OctreePointI = OrthoTree::UnigineAdapter::UnigineOrthoTreePoint<3, ivec3, BoundBox3i>;
    using WorldOctreePoint = OrthoTree::UnigineAdapter::UnigineOrthoTreePoint<3, Vec3, Unigine::WorldBoundBox>;

    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBox<3, vec3, Unigine::BoundBox, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxDs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBox<3, dvec3, BoundBox3d, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxIs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBox<3, ivec3, BoundBox3i, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using WorldOctreeBoxs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBox<3, Vec3, Unigine::WorldBoundBox, IS_LOOSE_TREE>;

    using OctreeBox = OctreeBoxs<true>;
    using OctreeBoxD = OctreeBoxDs<true>;
    using OctreeBoxI = OctreeBoxIs<true>;
    using WorldOctreeBox = WorldOctreeBoxs<true>;

    // Managed types

    using QuadtreePointM = OrthoTree::OrthoTreeManaged<QuadtreePoint>;
    using QuadtreePointMD = OrthoTree::OrthoTreeManaged<QuadtreePointD>;
    using QuadtreePointMI = OrthoTree::OrthoTreeManaged<QuadtreePointI>;

    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMs = OrthoTree::OrthoTreeManaged<QuadtreeBoxs<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMDs = OrthoTree::OrthoTreeManaged<QuadtreeBoxDs<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMIs = OrthoTree::OrthoTreeManaged<QuadtreeBoxIs<IS_LOOSE_TREE>>;

    using QuadtreeBoxM = QuadtreeBoxMs<true>;
    using QuadtreeBoxMD = QuadtreeBoxMDs<true>;
    using QuadtreeBoxMI = QuadtreeBoxMIs<true>;

    using OctreePointM = OrthoTree::OrthoTreeManaged<OctreePoint>;
    using OctreePointMD = OrthoTree::OrthoTreeManaged<OctreePointD>;
    using OctreePointMI = OrthoTree::OrthoTreeManaged<OctreePointI>;
    using WorldOctreePointM = OrthoTree::OrthoTreeManaged<WorldOctreePoint>;

    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMs = OrthoTree::OrthoTreeManaged<OctreeBoxs<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMDs = OrthoTree::OrthoTreeManaged<OctreeBoxDs<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMIs = OrthoTree::OrthoTreeManaged<OctreeBoxIs<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using WorldOctreeBoxMs = OrthoTree::OrthoTreeManaged<WorldOctreeBoxs<IS_LOOSE_TREE>>;

    using OctreeBoxM = OctreeBoxMs<true>;
    using OctreeBoxMD = OctreeBoxMDs<true>;
    using OctreeBoxMI = OctreeBoxMIs<true>;
    using WorldOctreeBoxM = WorldOctreeBoxMs<true>;

    // Map types: std::unordered_map<OrthoTree::index_t, entity>

    using QuadtreePointMap = OrthoTree::UnigineAdapter::UnigineOrthoTreePointMap<2, vec2, BoundBox2f>;
    using QuadtreePointMapD = OrthoTree::UnigineAdapter::UnigineOrthoTreePointMap<2, dvec2, BoundBox2d>;
    using QuadtreePointMapI = OrthoTree::UnigineAdapter::UnigineOrthoTreePointMap<2, ivec2, BoundBox2i>;

    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMaps = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBoxMap<2, vec2, BoundBox2f, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMapDs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBoxMap<2, dvec2, BoundBox2d, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMapIs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBoxMap<2, ivec2, BoundBox2i, IS_LOOSE_TREE>;

    using QuadtreeBoxMap = QuadtreeBoxMaps<true>;
    using QuadtreeBoxMapD = QuadtreeBoxMapDs<true>;
    using QuadtreeBoxMapI = QuadtreeBoxMapIs<true>;

    using OctreePointMap = OrthoTree::UnigineAdapter::UnigineOrthoTreePointMap<3, vec3, Unigine::BoundBox>;
    using OctreePointMapD = OrthoTree::UnigineAdapter::UnigineOrthoTreePointMap<3, dvec3, BoundBox3d>;
    using OctreePointMapI = OrthoTree::UnigineAdapter::UnigineOrthoTreePointMap<3, ivec3, BoundBox3i>;
    using WorldOctreePointMap = OrthoTree::UnigineAdapter::UnigineOrthoTreePointMap<3, Vec3, Unigine::WorldBoundBox>;

    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMaps = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBoxMap<3, vec3, Unigine::BoundBox, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMapDs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBoxMap<3, dvec3, BoundBox3d, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMapIs = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBoxMap<3, ivec3, BoundBox3i, IS_LOOSE_TREE>;
    template<bool IS_LOOSE_TREE = true>
    using WorldOctreeBoxMaps = OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBoxMap<3, Vec3, Unigine::WorldBoundBox, IS_LOOSE_TREE>;

    using OctreeBoxMap = OctreeBoxMaps<true>;
    using OctreeBoxMapD = OctreeBoxMapDs<true>;
    using OctreeBoxMapI = OctreeBoxMapIs<true>;
    using WorldOctreeBoxMap = WorldOctreeBoxMaps<true>;

    // Managed map types

    using QuadtreePointMapM = OrthoTree::OrthoTreeManaged<QuadtreePointMap>;
    using QuadtreePointMapMD = OrthoTree::OrthoTreeManaged<QuadtreePointMapD>;
    using QuadtreePointMapMI = OrthoTree::OrthoTreeManaged<QuadtreePointMapI>;

    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMapMs = OrthoTree::OrthoTreeManaged<QuadtreeBoxMaps<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMapMDs = OrthoTree::OrthoTreeManaged<QuadtreeBoxMapDs<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using QuadtreeBoxMapMIs = OrthoTree::OrthoTreeManaged<QuadtreeBoxMapIs<IS_LOOSE_TREE>>;

    using QuadtreeBoxMapM = QuadtreeBoxMapMs<true>;
    using QuadtreeBoxMapMD = QuadtreeBoxMapMDs<true>;
    using QuadtreeBoxMapMI = QuadtreeBoxMapMIs<true>;

    using OctreePointMapM = OrthoTree::OrthoTreeManaged<OctreePointMap>;
    using OctreePointMapMD = OrthoTree::OrthoTreeManaged<OctreePointMapD>;
    using OctreePointMapMI = OrthoTree::OrthoTreeManaged<OctreePointMapI>;
    using WorldOctreePointMapM = OrthoTree::OrthoTreeManaged<WorldOctreePointMap>;

    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMapMs = OrthoTree::OrthoTreeManaged<OctreeBoxMaps<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMapMDs = OrthoTree::OrthoTreeManaged<OctreeBoxMapDs<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using OctreeBoxMapMIs = OrthoTree::OrthoTreeManaged<OctreeBoxMapIs<IS_LOOSE_TREE>>;
    template<bool IS_LOOSE_TREE = true>
    using WorldOctreeBoxMapMs = OrthoTree::OrthoTreeManaged<WorldOctreeBoxMaps<IS_LOOSE_TREE>>;

    using OctreeBoxMapM = OctreeBoxMapMs<true>;
    using OctreeBoxMapMD = OctreeBoxMapMDs<true>;
    using OctreeBoxMapMI = OctreeBoxMapMIs<true>;
    using WorldOctreeBoxMapM = WorldOctreeBoxMapMs<true>;
  } // namespace Math
} // namespace Unigine
