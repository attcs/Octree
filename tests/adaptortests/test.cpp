#include "pch.h"

#define ORTHOTREE__PUBLIC_NODE_INTERFACE
#define ORTHOTREE__DEBUG_CHECKS


// clang-format off
#include "orthotree/octree.h"
#include "orthotree/serialization.h"
#include "orthotree/serialization/binary_archive.h"
#include "orthotree/serialization/adapters/eigen.h"
#include "orthotree/serialization/adapters/glm.h"
#include "orthotree/serialization/adapters/xyz.h"

#include "orthotree/serialization/adapters/boost.h"
#include "orthotree/serialization/adapters/cgal.h"

// Boost
#include "orthotree/adapters/boost.h"

// CGAL
#include "orthotree/adapters/cgal.h"

// Eigen
#include "orthotree/adapters/eigen.h"
#include <Eigen/Dense>

// glm
#include "orthotree/adapters/glm.h"
#include <glm/glm.hpp>

// XYZ
#include "orthotree/adapters/xyz.h"

// Unreal Engine
#define UNREAL_DUMMY_TYPES
#define UNREAL_DUMMY_TYPES__SUPPRESS_ASSERTS
#ifndef UNREAL_DUMMY_TYPES
#include "Math/Box.h"
#include "Math/Box2D.h"
#include "Math/Plane.h"
#include "Math/Ray.h"
#include "Math/Vector.h"
#include "Math/Vector2D.h"
#endif // !UNREAL_DUMMY_TYPES
#include "orthotree/adapters/unreal.h"

// UNIGINE Engine
#define UNIGINE_DUMMY_TYPES
#include "orthotree/adapters/unigine.h"

// clang-format on


#define EXPECT_EQ_UNORDERED(val1, val2) EXPECT_TRUE(std::ranges::is_permutation(val1, val2))
namespace
{
  // TODO: corePointTest2D
  // TODO: corePointTest4D
  // TODO: coreBoxTest2D
  // TODO: coreBoxTest3D

  // TODO: containerPointTest2D
  // TODO: containerPointTest3D
  // TODO: containerBoxTest3D


  template<int DIMENSION_NO, typename TVector, typename TOrthoTreeA>
  void vectorConv(TVector const& pointO, typename TOrthoTreeA::TVector& pointA)
  {
    for (int dimID = 0; dimID < DIMENSION_NO; ++dimID)
      TOrthoTreeA::GA::SetPointC(pointA, dimID, pointO[dimID]);
  }

  template<int DIMENSION_NO, typename TBox, typename TOrthoTreeA>
  void boxConv(TBox const& boxO, typename TOrthoTreeA::TBox& boxA)
  {
    for (int dimID = 0; dimID < DIMENSION_NO; ++dimID)
    {
      TOrthoTreeA::GA::SetBoxMinC(boxA, dimID, boxO.Min[dimID]);
      TOrthoTreeA::GA::SetBoxMaxC(boxA, dimID, boxO.Max[dimID]);
    }
  }


  // Boost

  template<int DIMENSION_NO, typename TRay, typename TVector, typename TOrthoTreeA>
  void rayConv(TRay const& rayO, typename boost::geometry::model::rayNd_t<DIMENSION_NO, typename TOrthoTreeA::TScalar>& rayA)
  {
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(rayO.Origin, rayA.origin);
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(rayO.Direction, rayA.direction);
  }

  template<int DIMENSION_NO, typename TPlane, typename TVector, typename TOrthoTreeA>
  void planeConv(TPlane const& planeO, typename boost::geometry::model::planeNd_t<DIMENSION_NO, typename TOrthoTreeA::TScalar>& planeA)
  {
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(planeO.Normal, planeA.normal);
    planeA.origo_distance = typename TOrthoTreeA::TScalar(planeO.OrigoDistance);
  }


  // CGAL

  template<int DIMENSION_NO, typename TRay, typename TVector, typename TOrthoTreeA>
  void rayConv(TRay const& rayO, CGAL::Ray_2<CGAL::Cartesian<double>>& rayA)
  {
    using namespace CGAL;

    auto const s = Point_2<Cartesian<double>>(rayO.Origin[0], rayO.Origin[1]);
    auto const v = Vector_2<Cartesian<double>>(rayO.Direction[0], rayO.Direction[1]);
    rayA = Ray_2<Cartesian<double>>(s, v);
  }

  template<int DIMENSION_NO, typename TPlane, typename TVector, typename TOrthoTreeA>
  void planeConv(TPlane const& planeO, CGAL::Plane_2& planeA)
  {
    vectorConv<2, TVector, TOrthoTreeA>(planeO.Normal, planeA.normal);
    planeA.offset = -typename TOrthoTreeA::TScalar(planeO.OrigoDistance);
  }

  template<int DIMENSION_NO, typename TRay, typename TVector, typename TOrthoTreeA>
  void rayConv(TRay const& rayO, CGAL::Ray_3<CGAL::Cartesian<double>>& rayA)
  {
    using namespace CGAL;

    auto const s = Point_3<Cartesian<double>>(rayO.origin[0], rayO.origin[1], rayO.origin[2]);
    auto const v = Vector_3<Cartesian<double>>(rayO.direction[0], rayO.direction[1], rayO.direction[2]);
    rayA = Ray_3<Cartesian<double>>(s, v);
  }

  template<int DIMENSION_NO, typename TPlane, typename TVector, typename TOrthoTreeA>
  void planeConv(TPlane const& planeO, CGAL::Plane_3<CGAL::Cartesian<double>>& planeA)
  {
    planeA = CGAL::Plane_3<CGAL::Cartesian<double>>(planeO.Normal[0], planeO.Normal[1], planeO.Normal[2], -planeO.OrigoDistance);
  }

  // Eigen

  template<int DIMENSION_NO, typename TRay, typename TVector, typename TOrthoTreeA>
  void rayConv(TRay const& rayO, Eigen::ParametrizedLine<typename TOrthoTreeA::TScalar, DIMENSION_NO>& rayA)
  {
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(rayO.Origin, rayA.origin());
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(rayO.Direction, rayA.direction());
  }

  template<int DIMENSION_NO, typename TPlane, typename TVector, typename TOrthoTreeA>
  void planeConv(TPlane const& planeO, typename Eigen::Hyperplane<typename TOrthoTreeA::TScalar, DIMENSION_NO, 0>& planeA)
  {
    typename TOrthoTreeA::TVector normalA;
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(planeO.Normal, normalA);
    planeA = Eigen::Hyperplane<typename TOrthoTreeA::TScalar, DIMENSION_NO>(normalA, typename TOrthoTreeA::TScalar(-planeO.OrigoDistance));
  }


  // glm

  template<int DIMENSION_NO, typename TRay, typename TVector, typename TOrthoTreeA>
  void rayConv(TRay const& rayO, typename glm::rayNd_t<DIMENSION_NO, typename TOrthoTreeA::TScalar>& rayA)
  {
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(rayO.Origin, rayA.origin);
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(rayO.Direction, rayA.direction);
  }

  template<int DIMENSION_NO, typename TPlane, typename TVector, typename TOrthoTreeA>
  void planeConv(TPlane const& planeO, typename glm::planeNd_t<DIMENSION_NO, typename TOrthoTreeA::TScalar>& planeA)
  {
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(planeO.Normal, planeA.normal);
    planeA.origo_distance = typename TOrthoTreeA::TScalar(planeO.OrigoDistance);
  }


  // Unreal

  template<int DIMENSION_NO, typename TRay, typename TVector, typename TOrthoTreeA>
  void rayConv(TRay const& rayO, FQuadtreePoint::TRay& rayA)
  {
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(rayO.Origin, rayA.Origin);
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(rayO.Direction, rayA.Direction);
  }

  template<int DIMENSION_NO, typename TPlane, typename TVector, typename TOrthoTreeA>
  void planeConv(TPlane const& planeO, FQuadtreePoint::TPlane& planeA)
  {
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(planeO.Normal, planeA.Direction);
    planeA.Origin = {};
  }


  template<int DIMENSION_NO, typename TRay, typename TVector, typename TOrthoTreeA>
  void rayConv(TRay const& rayO, FRay& rayA)
  {
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(rayO.Origin, rayA.Origin);
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(rayO.Direction, rayA.Direction);
  }

  template<int DIMENSION_NO, typename TPlane, typename TVector, typename TOrthoTreeA>
  void planeConv(TPlane const& planeO, FPlane& planeA)
  {
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(planeO.Normal, planeA);
    planeA.W = float(planeO.OrigoDistance);
  }


  // UNIGINE

  template<int DIMENSION_NO, typename TRay, typename TVector, typename TOrthoTreeA, typename TUnigineVector>
  void rayConv(TRay const& rayO, OrthoTree::UnigineAdapter::RayND<TUnigineVector>& rayA)
  {
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(rayO.Origin, rayA.point);
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(rayO.Direction, rayA.direction);
  }

  template<int DIMENSION_NO, typename TPlane, typename TVector, typename TOrthoTreeA, typename TUnigineVector>
  void planeConv(TPlane const& planeO, OrthoTree::UnigineAdapter::PlaneND<TUnigineVector>& planeA)
  {
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(planeO.Normal, planeA.normal);
    planeA.distance = typename TOrthoTreeA::TScalar(planeO.OrigoDistance);
  }


  // XYZ

  template<int DIMENSION_NO, typename TRay, typename TVector, typename TOrthoTreeA>
  void rayConv(TRay const& rayO, BasicTypesXYZ::Ray2D& rayA)
  {
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(rayO.Origin, rayA.BasePoint);
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(rayO.Direction, rayA.Heading);
  }

  template<int DIMENSION_NO, typename TPlane, typename TVector, typename TOrthoTreeA>
  void planeConv(TPlane const& planeO, BasicTypesXYZ::Plane2D& planeA)
  {
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(planeO.Normal, planeA.Normal);
    planeA.OrigoDistance = typename TOrthoTreeA::TScalar(planeO.OrigoDistance);
  }

  template<int DIMENSION_NO, typename TRay, typename TVector, typename TOrthoTreeA>
  void rayConv(TRay const& rayO, BasicTypesXYZ::Ray3D& rayA)
  {
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(rayO.Origin, rayA.BasePoint);
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(rayO.Direction, rayA.Heading);
  }

  template<int DIMENSION_NO, typename TPlane, typename TVector, typename TOrthoTreeA>
  void planeConv(TPlane const& planeO, BasicTypesXYZ::Plane3D& planeA)
  {
    vectorConv<DIMENSION_NO, TVector, TOrthoTreeA>(planeO.Normal, planeA.Normal);
    planeA.OrigoDistance = typename TOrthoTreeA::TScalar(planeO.OrigoDistance);
  }


  template<typename TOrthoTreeA>
  struct PointTestInputT
  {
    using TScalar = typename TOrthoTreeA::TScalar;
    using TVector = typename TOrthoTreeA::TVector;
    using TBox = typename TOrthoTreeA::TBox;
    using TRay = typename TOrthoTreeA::TRay;
    using TPlane = typename TOrthoTreeA::TPlane;

    std::vector<TVector> points;
    TVector pointOfkNN;
    TBox searchBox;
    TPlane searchPlane;
    std::vector<TPlane> frustumPlanes;
  };

  template<typename TPointTestInput, typename TOrthoTreeA>
  void corePointTest3D_Input(TPointTestInput& testdata)
  {
    using namespace OrthoTree;
    auto constexpr DIMENSION_NO = 3;

    using GeometryA = typename TOrthoTreeA::TScalar;

    using Vector = VectorND<DIMENSION_NO, GeometryA>;
    using Box = BoundingBoxND<DIMENSION_NO, GeometryA>;
    using Plane = PlaneND<DIMENSION_NO, GeometryA>;

    auto const sqrt3Reciproc = GeometryA(1.0 / std::sqrt(3.0));
    auto const sqrt2 = GeometryA(sqrt(2.0));
    auto const sqrt2Reciproc = GeometryA(1.0 / sqrt2);

    auto const points = std::vector{
      Vector{ 0.0, 0.0, 0.0 },
      Vector{ 1.0, 1.0, 1.0 },
      Vector{ 2.0, 2.0, 2.0 },
      Vector{ 3.0, 3.0, 3.0 },
      Vector{ 4.0, 4.0, 4.0 },
      Vector{ 0.0, 0.0, 4.0 },
      Vector{ 0.0, 4.0, 0.0 },
      Vector{ 4.0, 0.0, 0.0 },
      Vector{ 1.5, 1.5, 1.0 },
      Vector{ 1.0, 1.5, 1.5 },
      Vector{ 1.0, 1.0, 1.5 }
    };

    auto constexpr searchBox = Box{
      Vector{ 0.0, 0.0, 0.0 },
      Vector{ 2.0, 2.0, 2.0 }
    };

    auto const searchPlane = Plane{
      GeometryA(2.6), Vector{ sqrt3Reciproc, sqrt3Reciproc, sqrt3Reciproc }
    };
    auto const pointOfkNN = Vector{ 1.0, 1.0, 1.0 };

    // Cross-point of the planes: 2;2;2
    auto const frustumPlanes = std::vector<Plane>{

      { 2 * sqrt2,  { sqrt2Reciproc, sqrt2Reciproc, 0.0 } },
      { 2 * sqrt2,  { 0.0, sqrt2Reciproc, sqrt2Reciproc } },
      {       0.0, { sqrt2Reciproc, -sqrt2Reciproc, 0.0 } }
    };

    std::size_t pointNo = points.size();
    testdata.points.resize(pointNo);
    for (size_t pointID = 0; pointID < pointNo; ++pointID)
      vectorConv<DIMENSION_NO, Vector, TOrthoTreeA>(points[pointID], testdata.points[pointID]);

    boxConv<DIMENSION_NO, Box, TOrthoTreeA>(searchBox, testdata.searchBox);
    vectorConv<DIMENSION_NO, Vector, TOrthoTreeA>(pointOfkNN, testdata.pointOfkNN);
    planeConv<DIMENSION_NO, Plane, Vector, TOrthoTreeA>(searchPlane, testdata.searchPlane);

    testdata.frustumPlanes.resize(frustumPlanes.size());
    for (size_t planeID = 0; planeID < frustumPlanes.size(); ++planeID)
      planeConv<DIMENSION_NO, Plane, Vector, TOrthoTreeA>(frustumPlanes[planeID], testdata.frustumPlanes[planeID]);
  }

  template<typename TPointTestInput, typename TOrthoTreeA>
  void corePointTest3D_Check(TPointTestInput& testdata, bool doCheck)
  {
    using GA = typename TOrthoTreeA::GA;
    using GeometryA = typename TOrthoTreeA::TScalar;
    using EntityID = typename TOrthoTreeA::EntityID;

    auto const& [points, pointOfkNN, searchBox, searchPlane, frustumPlanes] = testdata;

    auto const pointNo = typename TOrthoTreeA::EntityID(points.size());
    auto const points_span = std::span(points.begin(), points.end() - 1);

    auto tree = TOrthoTreeA(points_span, 3, std::nullopt, 1);

    auto const entityIDsInBFSActual = tree.GetEntitiesBreadthFirst(TOrthoTreeA::SI::GetRootKey());
    auto const entityIDsInBFSExpected = std::vector<EntityID>{ 7, 6, 5, 0, 2, 1, 8, 9, 3, 4 };

    auto const entityIDsInDFSActual = tree.GetEntitiesDepthFirst(TOrthoTreeA::SI::GetRootKey());
    auto const entityIDsInDFSExpected = std::vector<EntityID>{ 0, 1, 8, 9, 7, 6, 5, 2, 3, 4 };

    auto const pointsInSearchBoxActual = tree.RangeSearch(searchBox, points);
    auto const pointsInSearchBoxExpected = std::vector<EntityID>{ 0, 1, 2, 8, 9 };

    auto const pointsInPlaneActual = tree.PlaneSearch(GA::GetPlaneOrigoDistance(searchPlane), GA::GetPlaneNormal(searchPlane), points, GeometryA(0.3));
    auto const pointsInPlaneExpected = std::vector<EntityID>{ 5, 6, 7, 8, 9 };

    auto const pointsInFrustumActual = tree.FrustumCulling(frustumPlanes, points, GeometryA(0.01));
    auto const pointsInFrustumExpected = std::vector<EntityID>{ 2, 3, 4 };

    tree.InsertIntoLeaf(pointNo - 1, points.back());
    tree.Erase(0, points[0]);
    auto const entityIDsInDFS_AfterErase_Actual = tree.GetEntitiesDepthFirst();
    auto const entityIDsInDFS_AfterErase_Expected = std::vector<EntityID>{ 0, 7, 9, 8, 6, 5, 4, 1, 2, 3 };

    auto pointsAfterErase = std::span(points).subspan(1);
    auto const entityIDsKNNActual = tree.GetNearestNeighbors(pointOfkNN, 3, pointsAfterErase);
    auto const entityIDsKNNExpected = std::vector<EntityID>{ 0, 9, 8, 7 };

    if (!doCheck)
      return;

    EXPECT_EQ(entityIDsInBFSExpected, entityIDsInBFSActual);
    EXPECT_EQ(entityIDsInDFSExpected, entityIDsInDFSActual);
    EXPECT_EQ_UNORDERED(pointsInSearchBoxExpected, pointsInSearchBoxActual);
    EXPECT_EQ_UNORDERED(pointsInPlaneExpected, pointsInPlaneActual);
    EXPECT_EQ_UNORDERED(pointsInFrustumExpected, pointsInFrustumActual);
    EXPECT_EQ(entityIDsInDFS_AfterErase_Expected, entityIDsInDFS_AfterErase_Actual);
    EXPECT_EQ_UNORDERED(entityIDsKNNExpected, entityIDsKNNActual);
  }

  template<typename TOrthoTreeA>
  static void corePointTest3D(bool doCheck = true) noexcept
  {
    using PointTestInput = PointTestInputT<TOrthoTreeA>;
    PointTestInput testdata;
    corePointTest3D_Input<PointTestInput, TOrthoTreeA>(testdata);
    corePointTest3D_Check<PointTestInput, TOrthoTreeA>(testdata, doCheck);
  }


  template<typename TOrthoTreeA>
  struct BoxTestInputT
  {
    using TScalar = typename TOrthoTreeA::TScalar;
    using TFPGeometry = typename TOrthoTreeA::TFloatScalar;
    using TVector = typename TOrthoTreeA::TVector;
    using TBox = typename TOrthoTreeA::TBox;
    using TRay = typename TOrthoTreeA::TRay;
    using TPlane = typename TOrthoTreeA::TPlane;

    std::vector<TBox> boxes;
    TVector pickPoint;
    TBox searchBox;
    TRay ray;
    TPlane searchPlane;
    std::vector<TPlane> frustumPlanes;
  };

  template<typename TBoxTestInput, typename TOrthoTreeA>
  void coreBoxTest2D_Input(TBoxTestInput& testdata)
  {
    using namespace OrthoTree;
    auto constexpr DIMENSION_NO = 2;

    using GeometryA = typename TOrthoTreeA::TScalar;

    using Vector = VectorND<DIMENSION_NO, GeometryA>;
    using Box = BoundingBoxND<DIMENSION_NO, GeometryA>;
    using Ray = RayND<DIMENSION_NO, GeometryA>;
    using Plane = PlaneND<DIMENSION_NO, GeometryA>;

    auto const sqrt2 = GeometryA(sqrt(2.0));
    auto const sqrt2Reciproc = GeometryA(1.0 / sqrt2);

    auto const boxes = std::vector{
      Box{ Vector{ GeometryA{ 0.0 }, GeometryA{ 0.0 } }, Vector{ GeometryA{ 1.0 }, GeometryA{ 1.0 } } },
      Box{ Vector{ GeometryA{ 1.0 }, GeometryA{ 1.0 } }, Vector{ GeometryA{ 2.0 }, GeometryA{ 2.0 } } },
      Box{ Vector{ GeometryA{ 2.0 }, GeometryA{ 2.0 } }, Vector{ GeometryA{ 3.0 }, GeometryA{ 3.0 } } },
      Box{ Vector{ GeometryA{ 3.0 }, GeometryA{ 3.0 } }, Vector{ GeometryA{ 4.0 }, GeometryA{ 4.0 } } },
      Box{ Vector{ GeometryA{ 1.2 }, GeometryA{ 1.2 } }, Vector{ GeometryA{ 2.8 }, GeometryA{ 2.8 } } }
    };

    auto const pickPoint = Vector{ 2.5, 2.5 };
    auto const searchBox = Box{
      Vector{ GeometryA{ 1.0 }, GeometryA{ 1.0 } },
      Vector{ GeometryA{ 3.1 }, GeometryA{ 3.1 } }
    };
    auto const ray = Ray{
      Vector{                 GeometryA{ 1.5 },                 GeometryA{ 2.5 } },
      Vector{ GeometryA(3.0 / std::sqrt(10.0)), GeometryA(1.0 / std::sqrt(10.0)) }
    };
    auto const frustumPlanes = std::vector{
      Plane{ GeometryA(2.0 * sqrt2),    Vector{ sqrt2Reciproc, sqrt2Reciproc } },
      Plane{        GeometryA(-2.0), Vector{ GeometryA(0.0), GeometryA(-1.0) } }
    };

    std::size_t boxNo = boxes.size();
    testdata.boxes.resize(boxNo);
    for (size_t boxID = 0; boxID < boxNo; ++boxID)
      boxConv<DIMENSION_NO, Box, TOrthoTreeA>(boxes[boxID], testdata.boxes[boxID]);

    boxConv<DIMENSION_NO, Box, TOrthoTreeA>(searchBox, testdata.searchBox);
    vectorConv<DIMENSION_NO, Vector, TOrthoTreeA>(pickPoint, testdata.pickPoint);
    rayConv<DIMENSION_NO, Ray, Vector, TOrthoTreeA>(ray, testdata.ray);

    testdata.frustumPlanes.resize(frustumPlanes.size());
    for (size_t planeID = 0; planeID < frustumPlanes.size(); ++planeID)
      planeConv<DIMENSION_NO, Plane, Vector, TOrthoTreeA>(frustumPlanes[planeID], testdata.frustumPlanes[planeID]);
  }

  template<typename TBoxTestInput, typename TOrthoTreeA>
  void containerBoxTest2D_Check(TBoxTestInput& testdata, bool doCheck)
  {
    using GA = typename TOrthoTreeA::GA;
    using GeometryA = typename TOrthoTreeA::TScalar;
    using FloatScalarA = typename TOrthoTreeA::TFloatScalar;
    using EntityID = typename TOrthoTreeA::EntityID;

    auto const& [boxes, pickPoint, searchBox, ray, searchPlane, frustumPlanes] = testdata;

    auto quadtree = TOrthoTreeA(
      boxes,
      3,            // max depth
      std::nullopt, // user-provided bounding Box for all
      1,            // max element in a node
      false         // parallel calculation option
    );

    // Collision detection
    auto const collidingIDPairsActual = quadtree.CollisionDetection(); //: { {1,4}, {2,4} }
    auto const collidingIDPairsExpected = std::vector<std::pair<EntityID, EntityID>>{
      { 1, 4 },
      { 2, 4 }
    };

    // Boxes within the range
    auto const insideBoxIDsActual = quadtree.RangeSearch(searchBox); //: { 1, 2, 4 }
    auto const insideBoxIDsExpected = std::vector<EntityID>{ 1, 2, 4 };

    // Overlapping Boxes with the range
    auto const overlappingBoxIDsActual = quadtree.RangeSearch(searchBox, OrthoTree::RangeSearchMode::Overlap); //: { 1, 2, 3, 4 }
    auto const overlappingBoxIDsExpected = std::vector<EntityID>{ 1, 2, 3, 4 };

    auto const pickedIDsActual = quadtree.PickSearch(pickPoint); //: { 2, 4 }
    auto const pickedIDsExpected = std::vector<EntityID>{ 2, 4 };

    auto const firstIntersectedBoxes = quadtree.RayIntersectedFirst(ray, FloatScalarA(0.01)); //: 2, 4

    auto const intersectedPointsActual =
      quadtree.RayIntersectedAll(GA::GetRayOrigin(ray), GA::GetRayDirection(ray), GeometryA(0.01)); //: { 4, 2, 3 } in distance order!
    auto const intersectedPointsExpected = std::vector<EntityID>{ 4, 2, 3 };

    auto const boxesInFrustumActual = quadtree.FrustumCulling(frustumPlanes, GeometryA(0.01));
    auto const boxesInFrustumExpected = std::vector<EntityID>{ 1, 2, 4 };

    auto const entityIDsInBFSActual = quadtree.GetEntitiesBreadthFirst();
    auto const entityIDsInBFSExpected = std::vector<EntityID>{ 4, 0, 1, 2, 3 };

    auto const entityIDsInDFSActual = quadtree.GetEntitiesDepthFirst();
    auto const entityIDsInDFSExpected = std::vector<EntityID>{ 0, 1, 4, 2, 3 };

    if (!doCheck)
      return;

    EXPECT_EQ_UNORDERED(collidingIDPairsExpected, collidingIDPairsActual);
    EXPECT_EQ_UNORDERED(insideBoxIDsExpected, insideBoxIDsActual);
    EXPECT_EQ_UNORDERED(overlappingBoxIDsExpected, overlappingBoxIDsActual);
    EXPECT_EQ_UNORDERED(pickedIDsExpected, pickedIDsActual);
    ASSERT_EQ(firstIntersectedBoxes.size(), 2);
    EXPECT_EQ(EntityID(2), firstIntersectedBoxes[0]);
    EXPECT_EQ(EntityID(4), firstIntersectedBoxes[1]);
    EXPECT_EQ(intersectedPointsExpected, intersectedPointsActual);
    EXPECT_EQ_UNORDERED(boxesInFrustumExpected, boxesInFrustumActual);
    EXPECT_EQ(entityIDsInDFSExpected, entityIDsInDFSActual);
    EXPECT_EQ(entityIDsInBFSExpected, entityIDsInBFSActual);

    // TODO: Plane intersection, Add, Erase
  }

  template<typename TOrthoTreeA>
  static void containerBoxTest2D(bool doCheck = true) noexcept
  {
    using BoxTestInput = BoxTestInputT<TOrthoTreeA>;
    BoxTestInput testdata;
    coreBoxTest2D_Input<BoxTestInput, TOrthoTreeA>(testdata);
    containerBoxTest2D_Check<BoxTestInput, TOrthoTreeA>(testdata, doCheck);
  }

} // namespace


namespace XYZAdapter
{
  TEST(XYZ_CoreTest, Point3D)
  {
    corePointTest3D<XYZ::OctreePoint>();
  }

  TEST(XYZ_ContainerTest, Box2D)
  {
    containerBoxTest2D<XYZ::QuadtreeBoxM>();
  }

  TEST(XYZ_SerializationTest, Box3D_Managed)
  {
    XYZ::OctreeBoxM tree(
      BasicTypesXYZ::BoundingBox3D{
        { 0.0f, 0.0f, 0.0f },
        { 1.0f, 1.0f, 1.0f }
      },
      3);

    tree.Add(BasicTypesXYZ::BoundingBox3D{
        { 0.1f, 0.1f, 0.1f },
        { 0.2f, 0.2f, 0.2f }
    });

    std::stringstream ss(std::ios::in | std::ios::out | std::ios::binary);
    {
      OrthoTree::BinaryOutputArchive ar_out(ss);
      ar_out& make_nvp("tree", tree);
    }

    ss.seekg(0);
    XYZ::OctreeBoxM tree_load;
    {
      OrthoTree::BinaryInputArchive ar_in(ss);
      ar_in& make_nvp("tree", tree_load);
    }

    EXPECT_EQ(tree.GetData().size(), tree_load.GetData().size());
    if (tree.GetData().size() > 0)
    {
      EXPECT_EQ(tree.GetData()[0].Min.x, tree_load.GetData()[0].Min.x);
    }
  }
} // namespace XYZAdapter

namespace BoostAdapter
{
  TEST(Boost_CoreTest, Point3D)
  {
    corePointTest3D<boost::geometry::octree_point>();
  }

  TEST(Boost_ContainerTest, Box2D)
  {
    containerBoxTest2D<boost::geometry::quadtree_box_m>();
  }

  TEST(Boost_SerializationTest, Point3D_Managed)
  {
    using point_t = boost::geometry::model::pointNd_t<3, double>;
    boost::geometry::octree_point_m tree(
      boost::geometry::model::boxNd_t<3, double>(point_t(0, 0, 0), point_t(1, 1, 1)),
      3);
    tree.Add(point_t(0.1, 0.1, 0.1));

    std::stringstream ss(std::ios::in | std::ios::out | std::ios::binary);
    {
      OrthoTree::BinaryOutputArchive ar_out(ss);
      ar_out& OrthoTree::make_nvp("tree", tree);
    }

    ss.seekg(0);
    boost::geometry::octree_point_m tree_load;
    {
      OrthoTree::BinaryInputArchive ar_in(ss);
      ar_in& make_nvp("tree", tree_load);
    }

    EXPECT_EQ(tree.GetData().size(), tree_load.GetData().size());
  }
} // namespace BoostAdapter

namespace CGALAdapter
{
  TEST(CGAL_CoreTest, Point3D)
  {
    corePointTest3D<CGAL::OctreePoint>();
  }

  TEST(CGAL_ContainerTest, Box2D)
  {
    containerBoxTest2D<CGAL::QuadtreeBoxM>();
  }

  TEST(CGAL_SerializationTest, Point3D_Managed)
  {
    CGAL::OctreePointM tree(
      CGAL::Bbox_3(0, 0, 0, 1, 1, 1),
      3);
    tree.Add(CGAL::Point_3<CGAL::Cartesian<double>>(0.1, 0.1, 0.1));

    std::stringstream ss(std::ios::in | std::ios::out | std::ios::binary);
    {
      OrthoTree::BinaryOutputArchive ar_out(ss);
      ar_out& make_nvp("tree", tree);
    }

    ss.seekg(0);
    CGAL::OctreePointM tree_load;
    {
      OrthoTree::BinaryInputArchive ar_in(ss);
      ar_in& make_nvp("tree", tree_load);
    }

    EXPECT_EQ(tree.GetData().size(), tree_load.GetData().size());
  }
} // namespace CGALAdapter

namespace EigenAdapter
{
  TEST(Eigen_CoreTest, Point3D)
  {
    corePointTest3D<Eigen::OctreePoint3d>();
  }

  TEST(Eigen_ContainerTest, Box2D)
  {
    containerBoxTest2D<Eigen::QuadtreeBoxM2d>();
  }

  TEST(Eigen_SerializationTest, Point3D_Managed)
  {
    Eigen::OctreePointM3d tree(
      Eigen::AlignedBox3d(Eigen::Vector3d(0.0, 0.0, 0.0), Eigen::Vector3d(1.0, 1.0, 1.0)),
      3);
    tree.Add(Eigen::Vector3d{ 0.1, 0.1, 0.1 });
    tree.Add(Eigen::Vector3d{ 0.9, 0.9, 0.9 });

    std::stringstream ss(std::ios::in | std::ios::out | std::ios::binary);
    {
      OrthoTree::BinaryOutputArchive ar_out(ss);
      ar_out& make_nvp("tree", tree);
    }

    ss.seekg(0);
    Eigen::OctreePointM3d tree_load;
    {
      OrthoTree::BinaryInputArchive ar_in(ss);
      ar_in& make_nvp("tree", tree_load);
    }

    EXPECT_EQ(tree.GetData().size(), tree_load.GetData().size());
    if (tree.GetData().size() > 0)
    {
      EXPECT_NEAR((tree.GetData()[0] - tree_load.GetData()[0]).norm(), 0.0, 0.001);
    }
  }

  TEST(Eigen_SerializationTest, DynamicMatrix_RoundTrip_And_CorruptedDimensionsThrow)
  {
    Eigen::MatrixXd matDyn(2, 3);
    matDyn << 1.0, 2.0, 3.0, 4.0, 5.0, 6.0;
    Eigen::Matrix<double, 3, Eigen::Dynamic> matFixedRows(3, 2);
    matFixedRows << 1.5, 2.5, 3.5, 4.5, 5.5, 6.5;

    std::stringstream ss(std::ios::in | std::ios::out | std::ios::binary);
    {
      OrthoTree::BinaryOutputArchive ar_out(ss);
      ar_out & matDyn & matFixedRows;
    }

    Eigen::MatrixXd matDynLoaded;
    Eigen::Matrix<double, 3, Eigen::Dynamic> matFixedRowsLoaded;
    {
      OrthoTree::BinaryInputArchive ar_in(ss);
      ar_in & matDynLoaded & matFixedRowsLoaded;
    }

    ASSERT_EQ(matDynLoaded.rows(), 2);
    ASSERT_EQ(matDynLoaded.cols(), 3);
    EXPECT_TRUE(matDynLoaded.isApprox(matDyn));
    ASSERT_EQ(matFixedRowsLoaded.rows(), 3);
    ASSERT_EQ(matFixedRowsLoaded.cols(), 2);
    EXPECT_TRUE(matFixedRowsLoaded.isApprox(matFixedRows));

    // Fixed row dimension mismatch must throw std::runtime_error instead of asserting in Eigen::resize
    {
      std::stringstream badSs(std::ios::in | std::ios::out | std::ios::binary);
      {
        OrthoTree::BinaryOutputArchive out(badSs);
        std::int64_t badRows = 5;
        std::int64_t cols = 2;
        OrthoTree::serialized_size_t sz = 10;
        out & badRows & cols & sz;
      }
      OrthoTree::BinaryInputArchive in(badSs);
      Eigen::Matrix<double, 3, Eigen::Dynamic> target;
      EXPECT_THROW((in & target), std::runtime_error);
    }

    // Huge corrupted dimensions on short stream must throw std::runtime_error without OOM
    {
      std::stringstream hugeSs(std::ios::in | std::ios::out | std::ios::binary);
      {
        OrthoTree::BinaryOutputArchive out(hugeSs);
        std::int64_t hugeRows = 1000000;
        std::int64_t hugeCols = 100;
        OrthoTree::serialized_size_t sz = 100000000u;
        out & hugeRows & hugeCols & sz;
      }
      OrthoTree::BinaryInputArchive in(hugeSs);
      Eigen::MatrixXd target;
      EXPECT_THROW((in & target), std::runtime_error);
    }
  }
} // namespace EigenAdapter


namespace glmAdapter
{
  TEST(glm_CoreTest, Point3D)
  {
    corePointTest3D<glm::octree_point>();
  }

  TEST(glm_ContainerTest, Box2D)
  {
    containerBoxTest2D<glm::quadtree_box_c>();
  }

  TEST(glm_SerializationTest, Point3D_Managed)
  {
    glm::octree_point_c tree(
      glm::box3{ glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(1.0f, 1.0f, 1.0f) },
      3);
    tree.Add(glm::vec3{ 0.1f, 0.1f, 0.1f });

    std::stringstream ss(std::ios::in | std::ios::out | std::ios::binary);
    {
      OrthoTree::BinaryOutputArchive ar_out(ss);
      ar_out& make_nvp("tree", tree);
    }

    ss.seekg(0);
    glm::octree_point_c tree_load;
    {
      OrthoTree::BinaryInputArchive ar_in(ss);
      ar_in& make_nvp("tree", tree_load);
    }

    EXPECT_EQ(tree.GetData().size(), tree_load.GetData().size());
    if (tree.GetData().size() > 0)
    {
      EXPECT_EQ(tree.GetData()[0].x, tree_load.GetData()[0].x);
    }
  }
} // namespace glmAdapter

namespace UnrealAdapter
{
  TEST(Unreal_CoreTest, Point3D)
  {
    corePointTest3D<FOctreePoint>(false);
  }

  TEST(Unreal_ContainerTest, Box2D)
  {
    containerBoxTest2D<FQuadtreeBoxC>(false);
  }
} // namespace UnrealAdapter

namespace UnigineAdapter
{
  using namespace Unigine::Math;

  // UNIGINE_DOUBLE is not defined here, so Vec3 is vec3 and WorldOctree* are single precision.
  // These are the types WorldOctree* resolve to in a UNIGINE_DOUBLE build.
  using WorldBoundBoxDouble = Unigine::DummyBoundBox<dvec3>;
  using WorldOctreePointDouble = OrthoTree::UnigineAdapter::UnigineOrthoTreePoint<3, dvec3, WorldBoundBoxDouble>;
  using WorldOctreePointMDouble = OrthoTree::OrthoTreeManaged<WorldOctreePointDouble>;
  template<bool IS_LOOSE_TREE = true>
  using WorldOctreeBoxMDoubles = OrthoTree::OrthoTreeManaged<OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBox<3, dvec3, WorldBoundBoxDouble, IS_LOOSE_TREE>>;
  using WorldOctreeBoxMDouble = WorldOctreeBoxMDoubles<true>;
  using WorldOctreeBoxMapMDouble = OrthoTree::OrthoTreeManaged<OrthoTree::UnigineAdapter::UnigineOrthoTreeBoundingBoxMap<3, dvec3, WorldBoundBoxDouble>>;

  static_assert(std::is_same_v<WorldOctreePoint::TVector, vec3> && std::is_same_v<WorldOctreeBox::TBox, Unigine::WorldBoundBox>);
  static_assert(std::is_same_v<WorldOctreeBoxM::TRay, WorldRay> && std::is_same_v<WorldOctreeBoxM::TPlane, WorldPlane>);
  static_assert(std::is_same_v<OctreeBoxM::TRay, Ray3f> && std::is_same_v<OctreeBoxMD::TPlane, Plane3d> && std::is_same_v<QuadtreeBoxMI::TBox, BoundBox2i>);

  // Sorted copy, so EXPECT_EQ prints the values on failure
  template<typename T>
  std::vector<T> sorted(std::vector<T> values)
  {
    std::ranges::sort(values);
    return values;
  }

  template<typename TEntityID>
  std::vector<std::pair<TEntityID, TEntityID>> sorted(std::vector<std::pair<TEntityID, TEntityID>> pairs)
  {
    for (auto& [first, second] : pairs)
      if (second < first)
        std::swap(first, second);
    std::ranges::sort(pairs);
    return pairs;
  }

  template<typename TTree>
  constexpr int dimensionOf() noexcept
  {
    return int(TTree::GA::DIMENSION_NO);
  }

  // Same value on each axis
  template<typename TTree>
  typename TTree::TVector makeVector(double x, double y, double z = 0.0)
  {
    using TScalar = typename TTree::TScalar;
    using TVector = typename TTree::TVector;
    if constexpr (dimensionOf<TTree>() == 2)
      return TVector(TScalar(x), TScalar(y));
    else
      return TVector(TScalar(x), TScalar(y), TScalar(z));
  }

  template<typename TTree>
  typename TTree::TVector makeDiagonal(double value)
  {
    return makeVector<TTree>(value, value, value);
  }

  template<typename TTree>
  typename TTree::TBox makeCube(double minimum, double maximum)
  {
    auto box = typename TTree::TBox{};
    box.minimum = makeDiagonal<TTree>(minimum);
    box.maximum = makeDiagonal<TTree>(maximum);
    return box;
  }

  // std::vector for the span trees, std::unordered_map keyed by index for the Map trees
  template<typename TTree, typename TGeometry>
  typename TTree::EntityContainer makeEntityContainer(std::vector<TGeometry> const& entities)
  {
    using EntityContainer = typename TTree::EntityContainer;
    if constexpr (requires { typename EntityContainer::key_type; })
    {
      auto container = EntityContainer{};
      for (std::size_t id = 0; id < entities.size(); ++id)
        container.emplace(typename TTree::EntityID(id), entities[id]);
      return container;
    }
    else
      return EntityContainer(entities.begin(), entities.end());
  }

  // Integer coordinates, so it runs on float, double and int trees
  template<typename TTree>
  void managedPointTest()
  {
    using EntityID = typename TTree::EntityID;

    auto points = std::vector<typename TTree::TVector>{
      makeDiagonal<TTree>(0), makeDiagonal<TTree>(1), makeDiagonal<TTree>(2), makeDiagonal<TTree>(3), makeDiagonal<TTree>(4),
      makeVector<TTree>(4, 0, 0), makeVector<TTree>(0, 4, 0),
    };
    if constexpr (dimensionOf<TTree>() == 3)
      points.push_back(makeVector<TTree>(0, 0, 4));

    auto tree = TTree(makeEntityContainer<TTree>(points), 3, std::nullopt, 1);
    EXPECT_GT(tree.GetCore().GetNodeCount(), 1u); // subdivided, not a single root node

    EXPECT_EQ((std::vector<EntityID>{ 0, 1, 2 }), sorted(tree.RangeSearch(makeCube<TTree>(0, 2))));
    EXPECT_EQ((std::vector<EntityID>{ 3 }), tree.GetNearestNeighbors(makeDiagonal<TTree>(3), 1));
    EXPECT_EQ((std::vector<EntityID>{ 2, 3, 4 }), sorted(tree.GetNearestNeighbors(makeDiagonal<TTree>(3), 3))); // 2 and 4 are equally far

    // Map entities carry their ID
    auto const newID = [&] {
      if constexpr (requires { typename TTree::EntityContainer::key_type; })
        return tree.Add(typename TTree::Entity{ EntityID(100), makeDiagonal<TTree>(1) });
      else
        return tree.Add(makeDiagonal<TTree>(1));
    }();
    ASSERT_TRUE(newID.has_value());
    EXPECT_EQ((std::vector<EntityID>{ 0, 1, 2, *newID }), sorted(tree.RangeSearch(makeCube<TTree>(0, 2))));
    EXPECT_TRUE(tree.Erase(*newID));
    EXPECT_EQ((std::vector<EntityID>{ 0, 1, 2 }), sorted(tree.RangeSearch(makeCube<TTree>(0, 2))));
  }

  // Integer coordinates, so it runs on float, double and int trees
  template<typename TTree>
  void managedBoxTest()
  {
    using EntityID = typename TTree::EntityID;

    auto const boxes = std::vector<typename TTree::TBox>{
      makeCube<TTree>(0, 2), makeCube<TTree>(1, 3), makeCube<TTree>(5, 7), makeCube<TTree>(4, 8), makeCube<TTree>(10, 11),
    };
    auto const tree = TTree(makeEntityContainer<TTree>(boxes), 3, std::nullopt, 1);
    EXPECT_GT(tree.GetCore().GetNodeCount(), 1u); // subdivided, not a single root node

    EXPECT_EQ((std::vector<std::pair<EntityID, EntityID>>{ { 0, 1 }, { 2, 3 } }), sorted(tree.CollisionDetection()));
    EXPECT_EQ((std::vector<EntityID>{ 0, 1 }), sorted(tree.RangeSearch(makeCube<TTree>(0, 3))));
    EXPECT_EQ((std::vector<EntityID>{ 2, 3 }), sorted(tree.PickSearch(makeDiagonal<TTree>(6))));
  }

  // Ray, plane and frustum queries of 3D floating point box trees
  template<typename TTree>
  void managedBoxQueryTest3D()
  {
    using EntityID = typename TTree::EntityID;
    using TScalar = typename TTree::TScalar;
    using TRay = typename TTree::TRay;
    using TPlane = typename TTree::TPlane;

    auto const boxes = std::vector<typename TTree::TBox>{
      makeCube<TTree>(0.0, 1.0), makeCube<TTree>(1.0, 2.0), makeCube<TTree>(2.0, 3.0), makeCube<TTree>(3.0, 4.0), makeCube<TTree>(1.2, 2.8),
    };
    auto const tree = TTree(makeEntityContainer<TTree>(boxes), 3, std::nullopt, 1);
    EXPECT_GT(tree.GetCore().GetNodeCount(), 1u); // subdivided, not a single root node
    auto const tolerance = typename TTree::TFloatScalar(0.01);

    EXPECT_EQ((std::vector<std::pair<EntityID, EntityID>>{ { 1, 4 }, { 2, 4 } }), sorted(tree.CollisionDetection()));
    EXPECT_EQ((std::vector<EntityID>{ 1, 2, 4 }), sorted(tree.RangeSearch(makeCube<TTree>(1.0, 3.1))));
    EXPECT_EQ((std::vector<EntityID>{ 1, 2, 3, 4 }), sorted(tree.RangeSearch(makeCube<TTree>(1.0, 3.1), OrthoTree::RangeSearchMode::Overlap)));
    EXPECT_EQ((std::vector<EntityID>{ 2, 4 }), sorted(tree.PickSearch(makeDiagonal<TTree>(2.5))));

    // Along the x axis at y = z = 1.5, in distance order
    auto const ray = TRay{ makeVector<TTree>(-1.0, 1.5, 1.5), makeVector<TTree>(1.0, 0.0, 0.0) };
    EXPECT_EQ((std::vector<EntityID>{ 1, 4 }), tree.RayIntersectedAll(ray, tolerance));
    // Also returns the other hits that are candidates in the same node
    auto const firstHits = tree.RayIntersectedFirst(ray, tolerance);
    EXPECT_NE(std::ranges::find(firstHits, EntityID(1)), firstHits.end());

    // x = 2.5
    auto const plane = TPlane{ makeVector<TTree>(1.0, 0.0, 0.0), TScalar(2.5) };
    EXPECT_EQ((std::vector<EntityID>{ 2, 4 }), sorted(tree.PlaneSearch(plane.distance, plane.normal, tolerance)));

    // z >= 1.5 and x + y + z <= 7.5
    auto const invSqrt3 = 1.0 / std::sqrt(3.0);
    auto const frustumPlanes = std::vector<TPlane>{
      TPlane{ makeVector<TTree>(0.0, 0.0, 1.0), TScalar(1.5) },
      TPlane{ makeDiagonal<TTree>(-invSqrt3), TScalar(-7.5 * invSqrt3) },
    };
    EXPECT_EQ((std::vector<EntityID>{ 1, 2, 4 }), sorted(tree.FrustumCulling(frustumPlanes, tolerance)));
  }


  TEST(Unigine_CoreTest, Point3D)
  {
    corePointTest3D<OctreePoint>();
  }

  TEST(Unigine_CoreTest, Point3Dd)
  {
    corePointTest3D<OctreePointD>();
  }

  TEST(Unigine_CoreTest, WorldPoint3D)
  {
    corePointTest3D<WorldOctreePoint>();
  }

  TEST(Unigine_CoreTest, WorldPoint3D_Double)
  {
    corePointTest3D<WorldOctreePointDouble>();
  }

  TEST(Unigine_ContainerTest, Box2D)
  {
    containerBoxTest2D<QuadtreeBoxM>();
  }

  TEST(Unigine_ContainerTest, Box2Dd)
  {
    containerBoxTest2D<QuadtreeBoxMD>();
  }

  TEST(Unigine_ContainerTest, Points)
  {
    managedPointTest<QuadtreePointM>();
    managedPointTest<QuadtreePointMD>();
    managedPointTest<QuadtreePointMI>();
    managedPointTest<OctreePointM>();
    managedPointTest<OctreePointMD>();
    managedPointTest<OctreePointMI>();
    managedPointTest<WorldOctreePointM>();
    managedPointTest<WorldOctreePointMDouble>();
  }

  TEST(Unigine_ContainerTest, PointMaps)
  {
    managedPointTest<QuadtreePointMapM>();
    managedPointTest<QuadtreePointMapMD>();
    managedPointTest<QuadtreePointMapMI>();
    managedPointTest<OctreePointMapM>();
    managedPointTest<OctreePointMapMD>();
    managedPointTest<OctreePointMapMI>();
    managedPointTest<WorldOctreePointMapM>();
  }

  TEST(Unigine_ContainerTest, Boxes)
  {
    managedBoxTest<QuadtreeBoxM>();
    managedBoxTest<QuadtreeBoxMD>();
    managedBoxTest<QuadtreeBoxMI>();
    managedBoxTest<OctreeBoxM>();
    managedBoxTest<OctreeBoxMD>();
    managedBoxTest<OctreeBoxMI>();
    managedBoxTest<WorldOctreeBoxM>();
    managedBoxTest<WorldOctreeBoxMDouble>();
  }

  TEST(Unigine_ContainerTest, Boxes_Strict)
  {
    managedBoxTest<QuadtreeBoxMs<false>>();
    managedBoxTest<QuadtreeBoxMIs<false>>();
    managedBoxTest<OctreeBoxMs<false>>();
    managedBoxTest<OctreeBoxMIs<false>>();
    managedBoxTest<WorldOctreeBoxMs<false>>();
  }

  TEST(Unigine_ContainerTest, BoxMaps)
  {
    managedBoxTest<QuadtreeBoxMapM>();
    managedBoxTest<QuadtreeBoxMapMD>();
    managedBoxTest<QuadtreeBoxMapMI>();
    managedBoxTest<QuadtreeBoxMapMs<false>>();
    managedBoxTest<OctreeBoxMapM>();
    managedBoxTest<OctreeBoxMapMD>();
    managedBoxTest<OctreeBoxMapMI>();
    managedBoxTest<OctreeBoxMapMs<false>>();
    managedBoxTest<WorldOctreeBoxMapM>();
    managedBoxTest<WorldOctreeBoxMapMDouble>();
  }

  TEST(Unigine_ContainerTest, BoxQueries3D)
  {
    managedBoxQueryTest3D<OctreeBoxM>();
    managedBoxQueryTest3D<OctreeBoxMD>();
    managedBoxQueryTest3D<WorldOctreeBoxM>();
    managedBoxQueryTest3D<WorldOctreeBoxMDouble>();
  }

  TEST(Unigine_ContainerTest, BoxQueries3D_Strict)
  {
    managedBoxQueryTest3D<OctreeBoxMs<false>>();
    managedBoxQueryTest3D<WorldOctreeBoxMs<false>>();
    managedBoxQueryTest3D<WorldOctreeBoxMDoubles<false>>();
  }

  TEST(Unigine_ContainerTest, BoxQueries3D_Map)
  {
    managedBoxQueryTest3D<OctreeBoxMapM>();
    managedBoxQueryTest3D<WorldOctreeBoxMapM>();
    managedBoxQueryTest3D<WorldOctreeBoxMapMDouble>();
  }

  TEST(Unigine_ContainerTest, BoundBox3D)
  {
    using EntityID = OctreeBoxM::EntityID;

    auto const boxes = std::vector<Unigine::BoundBox>{
      Unigine::BoundBox(vec3(0.0f, 0.0f, 0.0f), vec3(1.0f, 1.0f, 1.0f)), Unigine::BoundBox(vec3(1.0f, 1.0f, 1.0f), vec3(2.0f, 2.0f, 2.0f)),
      Unigine::BoundBox(vec3(2.0f, 2.0f, 2.0f), vec3(3.0f, 3.0f, 3.0f)), Unigine::BoundBox(vec3(3.0f, 3.0f, 3.0f), vec3(4.0f, 4.0f, 4.0f)),
      Unigine::BoundBox(vec3(1.2f, 1.2f, 1.2f), vec3(2.8f, 2.8f, 2.8f)),
    };

    auto const octree = OctreeBoxM(boxes, 3, std::nullopt, 1);

    EXPECT_EQ_UNORDERED((std::vector<std::pair<EntityID, EntityID>>{ { 1, 4 }, { 2, 4 } }), octree.CollisionDetection());
    EXPECT_EQ_UNORDERED((std::vector<EntityID>{ 1, 2, 4 }), octree.RangeSearch(Unigine::BoundBox(vec3(1.0f, 1.0f, 1.0f), vec3(3.1f, 3.1f, 3.1f))));
    EXPECT_EQ_UNORDERED((std::vector<EntityID>{ 2, 4 }), octree.PickSearch(vec3(2.5f, 2.5f, 2.5f)));
  }
} // namespace UnigineAdapter
