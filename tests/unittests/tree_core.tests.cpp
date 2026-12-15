#include "pch.h"

using namespace OrthoTree;
using namespace OrthoTreeTestHelpers;
using std::array;
using std::vector;

namespace StaticTree
{
  TEST(StaticTree, OctreeMap_Create)
  {
    auto const points = std::unordered_map<index_t, Point3D>{
      { 1,   Point3D{ 0.0, 0.0, 0.0 } },
      { 2,   Point3D{ 1.0, 0.0, 0.0 } },
      { 3,   Point3D{ 2.0, 0.0, 0.0 } },
      { 4,   Point3D{ 3.0, 0.0, 0.0 } },
      { 5,   Point3D{ 4.0, 4.0, 4.0 } },

      { 6,   Point3D{ 0.5, 0.0, 0.0 } },
      { 7,  Point3D{ 0.25, 0.0, 0.0 } },
      { 8, Point3D{ 0.25, 0.25, 0.0 } },
      { 9, Point3D{ 0.125, 0.0, 0.0 } },
    };

    auto const octree = StaticOctreePointMap(points, std::nullopt, std::nullopt, 1);
  }

  TEST(StaticTree, EmptyAndDefaultConstructed_SafeAccess)
  {
    StaticOctreePoint emptyTree;
    EXPECT_EQ(size_t(0), emptyTree.GetNodeCount());
    auto const box = emptyTree.GetBox();
    EXPECT_DOUBLE_EQ(0.0, box.Min[0]);
    EXPECT_DOUBLE_EQ(0.0, box.Max[0]);

    auto const children = emptyTree.GetNodeChildren(0);
    EXPECT_EQ(children.begin(), children.end());

    std::vector<Point3D> emptyPoints;
    EXPECT_TRUE(emptyTree.Create(emptyPoints, std::nullopt, std::nullopt));
    EXPECT_EQ(size_t(0), emptyTree.GetNodeCount());
  }

  TEST(StaticTree, GetMaxPossibleNodeCount_No256Overflow)
  {
    constexpr std::size_t N = 200;
    std::vector<Point2D> points;
    points.reserve(N);
    for (std::size_t i = 0; i < N; ++i)
      points.push_back({ static_cast<double>(i % 20), static_cast<double>(i / 20) });

    auto const fullBox = BoundingBox2D{
      { -1.0, -1.0 },
      { 25.0, 25.0 }
    };
    StaticQuadtreePoint tree(points, depth_t(5), fullBox, 1);
    EXPECT_GT(tree.GetNodeCount(), std::size_t(255));

    auto const found = tree.RangeSearch(fullBox, points);
    EXPECT_EQ(N, found.size());
  }

  TEST(StaticTree, RuleOfFive_CopyAndMove)
  {
    std::vector<Point3D> points = {
      { 0.0, 0.0, 0.0 },
      { 2.0, 2.0, 2.0 },
      { 5.0, 5.0, 5.0 },
      { 8.0, 8.0, 8.0 },
    };
    auto const queryBox = BoundingBox3D{
      { -1.0, -1.0, -1.0 },
      {  6.0,  6.0,  6.0 }
    };

    StaticOctreePoint original(points, 4, std::nullopt, 1);
    auto const expected = original.RangeSearch(queryBox, points);

    StaticOctreePoint copied(original);
    EXPECT_EQ(expected, copied.RangeSearch(queryBox, points));

    StaticOctreePoint copyAssigned;
    copyAssigned = original;
    EXPECT_EQ(expected, copyAssigned.RangeSearch(queryBox, points));

    StaticOctreePoint moved(std::move(copied));
    EXPECT_EQ(expected, moved.RangeSearch(queryBox, points));

    StaticOctreePoint moveAssigned;
    moveAssigned = std::move(copyAssigned);
    EXPECT_EQ(expected, moveAssigned.RangeSearch(queryBox, points));
  }
} // namespace StaticTree

namespace EntityAdapterFlexibilityTest
{
  // ============================================================
  // Test 1: Move-only entity with map-based container
  // Entity that wraps a geometry + payload, but is NOT copyable
  // ============================================================

  struct MoveOnlyEntity
  {
    Point3D position;
    std::unique_ptr<int> payload;

    MoveOnlyEntity() = default;
    MoveOnlyEntity(Point3D pos, int val)
    : position(pos)
    , payload(std::make_unique<int>(val))
    {}

    MoveOnlyEntity(MoveOnlyEntity&&) noexcept = default;
    MoveOnlyEntity& operator=(MoveOnlyEntity&&) noexcept = default;
    MoveOnlyEntity(MoveOnlyEntity const&) = delete;
    MoveOnlyEntity& operator=(MoveOnlyEntity const&) = delete;
  };

  struct MoveOnlyEntityAdapter : public PointEntityMapAdapter<Point3D, std::unordered_map<index_t, MoveOnlyEntity>>
  {
    using Base = PointEntityMapAdapter<Point3D, std::unordered_map<index_t, MoveOnlyEntity>>;

    static Point3D const& GetGeometry(MoveOnlyEntity const& entity) { return entity.position; }
    static Point3D const& GetGeometry(Base::Entity const& entity) { return entity.second.position; }
    static Point3D const& GetGeometry(Base::EntityContainerView entities, Base::EntityID entityID) { return entities.at(entityID).position; }
  };

  using MoveOnlyOctreeCore =
    OrthoTreeBase<MoveOnlyEntityAdapter, GeneralGeometryAdapterTemplate<3, Point3D, BoundingBox3D, Ray3D, Plane3D>, PointConfiguration<>>;

  using MoveOnlyOctreeContainer = OrthoTreeManaged<MoveOnlyOctreeCore>;

  // StrongEntityID / StrongIDEntityAdapter / StrongIDOctreeCore / StrongIDOctreeContainer are defined in test_helpers.h

  TEST(EntityAdapterFlexibilityTests, MoveOnlyEntity_CoreCreate)
  {
    auto entities = MoveOnlyEntityAdapter::EntityContainer{};
    entities.emplace(0, MoveOnlyEntity{ Point3D{ 0.0, 0.0, 0.0 }, 100 });
    entities.emplace(1, MoveOnlyEntity{ Point3D{ 1.0, 1.0, 1.0 }, 200 });
    entities.emplace(2, MoveOnlyEntity{ Point3D{ 2.0, 2.0, 2.0 }, 300 });
    entities.emplace(3, MoveOnlyEntity{ Point3D{ 3.0, 3.0, 3.0 }, 400 });
    entities.emplace(4, MoveOnlyEntity{ Point3D{ 4.0, 4.0, 4.0 }, 500 });

    MoveOnlyOctreeCore tree;
    tree.Create(entities, 3, std::nullopt, 2);

    auto const box = tree.GetBox();
    EXPECT_TRUE((true));
  }

  TEST(EntityAdapterFlexibilityTests, MoveOnlyEntity_CoreRangeSearch)
  {
    auto entities = MoveOnlyEntityAdapter::EntityContainer{};
    entities.emplace(0, MoveOnlyEntity{ Point3D{ 0.0, 0.0, 0.0 }, 10 });
    entities.emplace(1, MoveOnlyEntity{ Point3D{ 1.0, 1.0, 1.0 }, 20 });
    entities.emplace(2, MoveOnlyEntity{ Point3D{ 2.0, 2.0, 2.0 }, 30 });
    entities.emplace(3, MoveOnlyEntity{ Point3D{ 3.0, 3.0, 3.0 }, 40 });
    entities.emplace(4, MoveOnlyEntity{ Point3D{ 4.0, 4.0, 4.0 }, 50 });

    auto tree = MoveOnlyOctreeCore();
    MoveOnlyOctreeCore::Create(tree, entities, 3, std::nullopt, 2);

    auto const searchBox = BoundingBox3D{
      Point3D{ 0.5, 0.5, 0.5 },
      Point3D{ 2.5, 2.5, 2.5 }
    };
    auto results = tree.RangeSearch(searchBox, entities);

    EXPECT_EQ(std::size_t(2), results.size());
    std::ranges::sort(results);
    EXPECT_EQ(index_t(1), results[0]);
    EXPECT_EQ(index_t(2), results[1]);
  }

  TEST(EntityAdapterFlexibilityTests, MoveOnlyEntity_CoreInsert)
  {
    auto entities = MoveOnlyEntityAdapter::EntityContainer{};
    entities.emplace(0, MoveOnlyEntity{ Point3D{ 0.0, 0.0, 0.0 }, 10 });
    entities.emplace(1, MoveOnlyEntity{ Point3D{ 4.0, 4.0, 4.0 }, 20 });

    auto tree = MoveOnlyOctreeCore();
    MoveOnlyOctreeCore::Create(tree, entities, 3, std::nullopt, 2);

    entities.emplace(2, MoveOnlyEntity{ Point3D{ 2.0, 2.0, 2.0 }, 30 });
    bool inserted = tree.Insert(index_t(2), Point3D{ 2.0, 2.0, 2.0 }, entities);
    EXPECT_TRUE((inserted));

    auto const searchBox = BoundingBox3D{
      Point3D{ 1.5, 1.5, 1.5 },
      Point3D{ 2.5, 2.5, 2.5 }
    };
    auto results = tree.RangeSearch(searchBox, entities);
    EXPECT_EQ(std::size_t(1), results.size());
    EXPECT_EQ(index_t(2), results[0]);
  }

  TEST(EntityAdapterFlexibilityTests, MoveOnlyEntity_ContainerCreate)
  {
    auto entities = MoveOnlyEntityAdapter::EntityContainer{};
    entities.emplace(0, MoveOnlyEntity{ Point3D{ 0.0, 0.0, 0.0 }, 100 });
    entities.emplace(1, MoveOnlyEntity{ Point3D{ 1.0, 1.0, 1.0 }, 200 });
    entities.emplace(2, MoveOnlyEntity{ Point3D{ 2.0, 2.0, 2.0 }, 300 });
    entities.emplace(3, MoveOnlyEntity{ Point3D{ 3.0, 3.0, 3.0 }, 400 });
    entities.emplace(4, MoveOnlyEntity{ Point3D{ 4.0, 4.0, 4.0 }, 500 });

    auto tree = MoveOnlyOctreeContainer(std::move(entities), 3, std::nullopt, 2);

    auto const& data = tree.GetData();
    EXPECT_EQ(std::size_t(5), data.size());
  }

  TEST(EntityAdapterFlexibilityTests, MoveOnlyEntity_ContainerRangeSearch)
  {
    auto entities = MoveOnlyEntityAdapter::EntityContainer{};
    entities.emplace(0, MoveOnlyEntity{ Point3D{ 0.0, 0.0, 0.0 }, 10 });
    entities.emplace(1, MoveOnlyEntity{ Point3D{ 1.0, 1.0, 1.0 }, 20 });
    entities.emplace(2, MoveOnlyEntity{ Point3D{ 2.0, 2.0, 2.0 }, 30 });
    entities.emplace(3, MoveOnlyEntity{ Point3D{ 3.0, 3.0, 3.0 }, 40 });
    entities.emplace(4, MoveOnlyEntity{ Point3D{ 4.0, 4.0, 4.0 }, 50 });

    auto tree = MoveOnlyOctreeContainer(std::move(entities), 3, std::nullopt, 2);

    auto const searchBox = BoundingBox3D{
      Point3D{ 0.5, 0.5, 0.5 },
      Point3D{ 2.5, 2.5, 2.5 }
    };
    auto results = tree.RangeSearch(searchBox);

    EXPECT_EQ(std::size_t(2), results.size());
    std::ranges::sort(results);
    EXPECT_EQ(index_t(1), results[0]);
    EXPECT_EQ(index_t(2), results[1]);
  }

  TEST(EntityAdapterFlexibilityTests, StrongEntityID_CoreCreate)
  {
    auto entities = StrongIDEntityAdapter::EntityContainer{};
    entities.emplace(StrongEntityID{ 0 }, Point3D{ 0.0, 0.0, 0.0 });
    entities.emplace(StrongEntityID{ 1 }, Point3D{ 1.0, 1.0, 1.0 });
    entities.emplace(StrongEntityID{ 2 }, Point3D{ 2.0, 2.0, 2.0 });
    entities.emplace(StrongEntityID{ 3 }, Point3D{ 3.0, 3.0, 3.0 });
    entities.emplace(StrongEntityID{ 4 }, Point3D{ 4.0, 4.0, 4.0 });

    auto tree = StrongIDOctreeCore();
    StrongIDOctreeCore::Create(tree, entities, 3, std::nullopt, 2);

    auto const box = tree.GetBox();
    EXPECT_TRUE((true));
  }

  TEST(EntityAdapterFlexibilityTests, StrongEntityID_CoreRangeSearch)
  {
    auto entities = StrongIDEntityAdapter::EntityContainer{};
    entities.emplace(StrongEntityID{ 0 }, Point3D{ 0.0, 0.0, 0.0 });
    entities.emplace(StrongEntityID{ 1 }, Point3D{ 1.0, 1.0, 1.0 });
    entities.emplace(StrongEntityID{ 2 }, Point3D{ 2.0, 2.0, 2.0 });
    entities.emplace(StrongEntityID{ 3 }, Point3D{ 3.0, 3.0, 3.0 });
    entities.emplace(StrongEntityID{ 4 }, Point3D{ 4.0, 4.0, 4.0 });

    auto tree = StrongIDOctreeCore();
    StrongIDOctreeCore::Create(tree, entities, 3, std::nullopt, 2);

    auto const searchBox = BoundingBox3D{
      Point3D{ 0.5, 0.5, 0.5 },
      Point3D{ 2.5, 2.5, 2.5 }
    };
    auto results = tree.RangeSearch(searchBox, entities);

    EXPECT_EQ(std::size_t(2), results.size());
    std::ranges::sort(results);
    EXPECT_TRUE((StrongEntityID{ 1 } == results[0]));
    EXPECT_TRUE((StrongEntityID{ 2 } == results[1]));
  }

  TEST(EntityAdapterFlexibilityTests, StrongEntityID_CoreInsert)
  {
    auto entities = StrongIDEntityAdapter::EntityContainer{};
    entities.emplace(StrongEntityID{ 0 }, Point3D{ 0.0, 0.0, 0.0 });
    entities.emplace(StrongEntityID{ 1 }, Point3D{ 4.0, 4.0, 4.0 });

    auto tree = StrongIDOctreeCore();
    StrongIDOctreeCore::Create(tree, entities, 3, std::nullopt, 2);

    entities.emplace(StrongEntityID{ 2 }, Point3D{ 2.0, 2.0, 2.0 });
    bool inserted = tree.Insert(StrongEntityID{ 2 }, Point3D{ 2.0, 2.0, 2.0 }, entities);
    EXPECT_TRUE((inserted));

    auto const searchBox = BoundingBox3D{
      Point3D{ 1.5, 1.5, 1.5 },
      Point3D{ 2.5, 2.5, 2.5 }
    };
    auto results = tree.RangeSearch(searchBox, entities);
    EXPECT_EQ(std::size_t(1), results.size());
    EXPECT_TRUE((StrongEntityID{ 2 } == results[0]));
  }

  TEST(EntityAdapterFlexibilityTests, StrongEntityID_CoreErase)
  {
    auto entities = StrongIDEntityAdapter::EntityContainer{};
    entities.emplace(StrongEntityID{ 0 }, Point3D{ 0.0, 0.0, 0.0 });
    entities.emplace(StrongEntityID{ 1 }, Point3D{ 1.0, 1.0, 1.0 });
    entities.emplace(StrongEntityID{ 2 }, Point3D{ 2.0, 2.0, 2.0 });
    entities.emplace(StrongEntityID{ 3 }, Point3D{ 4.0, 4.0, 4.0 });

    auto tree = StrongIDOctreeCore();
    StrongIDOctreeCore::Create(tree, entities, 3, std::nullopt, 2);

    bool erased = tree.Erase(StrongEntityID{ 1 }, Point3D{ 1.0, 1.0, 1.0 });
    EXPECT_TRUE((erased));

    auto const searchBox = BoundingBox3D{
      Point3D{ 0.5, 0.5, 0.5 },
      Point3D{ 1.5, 1.5, 1.5 }
    };
    auto results = tree.RangeSearch(searchBox, entities);
    EXPECT_EQ(std::size_t(0), results.size());
  }

  TEST(EntityAdapterFlexibilityTests, StrongEntityID_ContainerCreate)
  {
    auto entities = StrongIDEntityAdapter::EntityContainer{};
    entities.emplace(StrongEntityID{ 0 }, Point3D{ 0.0, 0.0, 0.0 });
    entities.emplace(StrongEntityID{ 1 }, Point3D{ 1.0, 1.0, 1.0 });
    entities.emplace(StrongEntityID{ 2 }, Point3D{ 2.0, 2.0, 2.0 });
    entities.emplace(StrongEntityID{ 3 }, Point3D{ 3.0, 3.0, 3.0 });
    entities.emplace(StrongEntityID{ 4 }, Point3D{ 4.0, 4.0, 4.0 });

    auto tree = StrongIDOctreeContainer(entities, 3, std::nullopt, 2);

    auto const& data = tree.GetData();
    EXPECT_EQ(std::size_t(5), data.size());
  }

  TEST(EntityAdapterFlexibilityTests, StrongEntityID_ContainerAdd)
  {
    auto entities = StrongIDEntityAdapter::EntityContainer{};
    entities.emplace(StrongEntityID{ 0 }, Point3D{ 0.0, 0.0, 0.0 });
    entities.emplace(StrongEntityID{ 1 }, Point3D{ 4.0, 4.0, 4.0 });

    auto tree = StrongIDOctreeContainer(entities, 3, std::nullopt, 2);

    auto added = tree.Add(
      StrongIDEntityAdapter::Entity{
        StrongEntityID{ 2 },
        Point3D{ 2.0, 2.0, 2.0 }
    });
    EXPECT_TRUE((added.has_value()));

    auto const searchBox = BoundingBox3D{
      Point3D{ 1.5, 1.5, 1.5 },
      Point3D{ 2.5, 2.5, 2.5 }
    };
    auto results = tree.RangeSearch(searchBox);
    EXPECT_EQ(std::size_t(1), results.size());
    EXPECT_TRUE((StrongEntityID{ 2 } == results[0]));
  }

  TEST(EntityAdapterFlexibilityTests, StrongEntityID_ContainerErase)
  {
    auto entities = StrongIDEntityAdapter::EntityContainer{};
    entities.emplace(StrongEntityID{ 0 }, Point3D{ 0.0, 0.0, 0.0 });
    entities.emplace(StrongEntityID{ 1 }, Point3D{ 1.0, 1.0, 1.0 });
    entities.emplace(StrongEntityID{ 2 }, Point3D{ 2.0, 2.0, 2.0 });
    entities.emplace(StrongEntityID{ 3 }, Point3D{ 4.0, 4.0, 4.0 });

    auto tree = StrongIDOctreeContainer(entities, 3, std::nullopt, 2);

    bool erased = tree.Erase(StrongEntityID{ 1 });
    EXPECT_TRUE((erased));

    auto const searchBox = BoundingBox3D{
      Point3D{ 0.5, 0.5, 0.5 },
      Point3D{ 1.5, 1.5, 1.5 }
    };
    auto results = tree.RangeSearch(searchBox);
    EXPECT_EQ(std::size_t(0), results.size());
  }

  TEST(EntityAdapterFlexibilityTests, StrongEntityID_ContainerUpdate)
  {
    auto entities = StrongIDEntityAdapter::EntityContainer{};
    entities.emplace(StrongEntityID{ 0 }, Point3D{ 0.0, 0.0, 0.0 });
    entities.emplace(StrongEntityID{ 1 }, Point3D{ 1.0, 1.0, 1.0 });
    entities.emplace(StrongEntityID{ 2 }, Point3D{ 4.0, 4.0, 4.0 });

    auto tree = StrongIDOctreeContainer(entities, 3, std::nullopt, 2);

    bool updated = tree.Update(
      {
        StrongEntityID{ 1 },
        Point3D{ 3.0, 3.0, 3.0 }
    });
    EXPECT_TRUE((updated));

    auto const oldSearchBox = BoundingBox3D{
      Point3D{ 0.5, 0.5, 0.5 },
      Point3D{ 1.5, 1.5, 1.5 }
    };
    auto oldResults = tree.RangeSearch(oldSearchBox);
    EXPECT_EQ(std::size_t(0), oldResults.size());

    auto const newSearchBox = BoundingBox3D{
      Point3D{ 2.5, 2.5, 2.5 },
      Point3D{ 3.5, 3.5, 3.5 }
    };
    auto newResults = tree.RangeSearch(newSearchBox);
    EXPECT_EQ(std::size_t(1), newResults.size());
    EXPECT_TRUE((StrongEntityID{ 1 } == newResults[0]));
  }

  TEST(EntityAdapterFlexibilityTests, StrongEntityID_ContainerPickSearch)
  {
    auto entities = StrongIDEntityAdapter::EntityContainer{};
    entities.emplace(StrongEntityID{ 10 }, Point3D{ 1.0, 1.0, 1.0 });
    entities.emplace(StrongEntityID{ 20 }, Point3D{ 2.0, 2.0, 2.0 });
    entities.emplace(StrongEntityID{ 30 }, Point3D{ 3.0, 3.0, 3.0 });

    auto tree = StrongIDOctreeContainer(entities, 3, std::nullopt, 2);

    auto results = tree.PickSearch(Point3D{ 2.0, 2.0, 2.0 }, 0.1);
    EXPECT_EQ(std::size_t(1), results.size());
    EXPECT_TRUE((StrongEntityID{ 20 } == results[0]));
  }
} // namespace EntityAdapterFlexibilityTest

namespace DynamicVsStaticTest
{
  template<dim_t DIM, bool IS_POINT, bool IS_LOOSE>
  void _compare()
  {
    using PointD = PointND<DIM>;
    using BoxD = BoundingBoxND<DIM>;
    using EntityGeometry = std::conditional_t<IS_POINT, PointD, BoxD>;

    auto const domain = BoxD{
      {  0.0,  0.0,  0.0 },
      { 10.0, 10.0, 10.0 }
    };
    auto const maxDepth = depth_t{ 10 };
    auto const maxElement = std::size_t{ 2 };

    auto entities = vector<EntityGeometry>();
    if constexpr (IS_POINT)
    {
      entities = {
        PointD{ 1.0, 1.0, 1.0 },
        PointD{ 1.1, 1.1, 1.1 },
        PointD{ 5.0, 5.0, 5.0 },
        PointD{ 9.0, 9.0, 9.0 },
        PointD{ 9.1, 9.1, 9.1 }
      };
    }
    else
    {
      entities = {
        BoxD{ { 1.0, 1.0, 1.0 }, { 2.0, 2.0, 2.0 } },
        BoxD{ { 1.1, 1.1, 1.1 }, { 2.1, 2.1, 2.1 } },
        BoxD{ { 4.5, 4.5, 4.5 }, { 5.5, 5.5, 5.5 } },
        BoxD{ { 8.0, 8.0, 8.0 }, { 9.0, 9.0, 9.0 } },
        BoxD{ { 8.1, 8.1, 8.1 }, { 9.1, 9.1, 9.1 } }
      };
    }

    using TreeDynamic = std::conditional_t<IS_POINT, OrthoTreePointND<DIM>, OrthoTreeBoxND<DIM, IS_LOOSE>>;
    using TreeStatic = std::conditional_t<IS_POINT, StaticOrthoTreePointND<DIM>, StaticOrthoTreeBoxND<DIM, IS_LOOSE>>;

    auto treeDynamic = TreeDynamic(entities, maxDepth, domain, maxElement);
    auto treeStatic = TreeStatic(entities, maxDepth, domain, maxElement);

    EXPECT_EQ(treeDynamic.GetNodeCount(), treeStatic.GetNodeCount());
    EXPECT_TRUE((treeDynamic.IsEqualTo(treeStatic)));
    EXPECT_TRUE((treeStatic.IsEqualTo(treeDynamic)));

    if (entities.size() > 0)
    {
      auto entitiesModified = entities;
      if constexpr (IS_POINT)
        entitiesModified[0][0] += 2.0;
      else
        entitiesModified[0].Min[0] -= 1.5;

      auto treeStaticModified = TreeStatic(entitiesModified, maxDepth, domain, maxElement);
      EXPECT_FALSE((treeDynamic.IsEqualTo(treeStaticModified)));
    }
  }

  TEST(DynamicVsStaticTest, ComparisonTest_MBR_NotLoose)
  {
    _compare<3, false, false>();
  }

  TEST(DynamicVsStaticTest, ComparisonTest_MBR_Loose)
  {
    _compare<3, false, true>();
  }
} // namespace DynamicVsStaticTest

namespace DynamicHashCoreInsertTest
{
  TEST(DynamicHashCoreInsertTest, CoreInsert_SpanOfGeometry_2D)
  {
    using Tree = OrthoTreeBoxND<2>;
    using Box = BoundingBoxND<2>;

    auto core = Tree();
    core.Init(
      Box{
        {  0.0,  0.0 },
        { 10.0, 10.0 }
      },
      5,
      2);

    auto const entities = std::vector<Box>{
      { { 1.0, 1.0 }, { 2.0, 2.0 } },
      { { 3.0, 3.0 }, { 4.0, 4.0 } }
    };

    auto const existing = std::vector<Box>{};
    bool success = core.Insert(std::span(entities), std::span(existing));
    EXPECT_TRUE((success));
    EXPECT_EQ(size_t(2), core.GetEntitiesBreadthFirst().size());
  }

  TEST(DynamicHashCoreInsertTest, CoreInsert_VectorOfPair_3D)
  {
    using Tree = OrthoTreeBoxND<3>;
    using Box = BoundingBoxND<3>;
    using EntityID = Tree::EntityID;

    auto core = Tree();
    core.Init(
      Box{
        {  0.0,  0.0,  0.0 },
        { 10.0, 10.0, 10.0 }
      },
      5,
      2);

    auto const newEntities = std::vector<std::pair<EntityID, Box>>{
      { 1, { { 1.0, 1.0, 1.0 }, { 2.0, 2.0, 2.0 } } },
      { 0, { { 3.0, 3.0, 3.0 }, { 4.0, 4.0, 4.0 } } }
    };

    auto const existing = std::vector<Box>{};
    bool success = core.Insert(newEntities, std::span(existing));
    EXPECT_TRUE((success));
    EXPECT_EQ(size_t(2), core.GetEntitiesBreadthFirst().size());
  }

  TEST(DynamicHashCoreInsertTest, CoreInsert_VectorOfEntityStruct_6D)
  {
    using Tree = OrthoTreePointND<6>;
    using Point = PointND<6>;
    using EntityID = Tree::EntityID;

    auto core = Tree();
    core.Init(
      BoundingBoxND<6>{
        {  0.0,  0.0,  0.0,  0.0,  0.0,  0.0 },
        { 10.0, 10.0, 10.0, 10.0, 10.0, 10.0 }
      },
      5,
      2);

    struct MyEntity
    {
      EntityID id;
      Point pt;
    };

    auto const newEntities = std::vector<MyEntity>{
      { 5, { 1.0, 1.0, 1.0, 1.0, 1.0, 1.0 } },
      { 6, { 3.0, 3.0, 3.0, 3.0, 3.0, 3.0 } }
    };

    auto const existing = std::vector<Point>{};
    bool success = core.Insert(newEntities, std::span(existing));
    EXPECT_TRUE((success));
    EXPECT_EQ(size_t(2), core.GetEntitiesBreadthFirst().size());
  }

  TEST(DynamicHashCoreInsertTest, CoreInsert_SpanOfGeometry_12D)
  {
    using Tree = OrthoTreePointND<12>;
    using Point = PointND<12>;

    auto core = Tree();
    core.Init(
      BoundingBoxND<12>{
        {  0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0 },
        { 10.0, 10.0, 10.0, 10.0, 10.0, 10.0, 10.0, 10.0, 10.0, 10.0, 10.0, 10.0 }
      },
      5,
      2);

    auto const entities = std::vector<Point>{
      { 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0 },
      { 3.0, 3.0, 3.0, 3.0, 3.0, 3.0, 3.0, 3.0, 3.0, 3.0, 3.0, 3.0 }
    };

    auto const existing = std::vector<Point>{};
    bool success = core.Insert(std::span(entities), std::span(existing));
    EXPECT_TRUE((success));
    EXPECT_EQ(size_t(2), core.GetEntitiesBreadthFirst().size());
  }
} // namespace DynamicHashCoreInsertTest

namespace OrthoTreeManagedAddTest
{
  TEST(OrthoTreeManagedAddTest, ContainerAdd_SpanOfGeometry_2D)
  {
    using Container = OrthoTreeBoxManagedND<2>;
    using Box = BoundingBoxND<2>;

    auto container = Container();
    container.Init(
      Box{
        {  0.0,  0.0 },
        { 10.0, 10.0 }
      },
      5,
      2);

    auto const entities = std::vector<Box>{
      { { 1.0, 1.0 }, { 2.0, 2.0 } },
      { { 3.0, 3.0 }, { 4.0, 4.0 } }
    };

    container.Add(std::span(entities), SeqExec{});
    EXPECT_EQ(size_t(2), container.GetEntitiesBreadthFirst().size());
  }

  TEST(OrthoTreeManagedAddTest, ContainerAdd_VectorOfGeometry_3D)
  {
    using Container = OrthoTreeBoxManagedND<3>;
    using Box = BoundingBoxND<3>;

    auto container = Container();
    container.Init(
      Box{
        {  0.0,  0.0,  0.0 },
        { 10.0, 10.0, 10.0 }
      },
      5,
      2);

    auto const entities = std::vector<Box>{
      { { 1.0, 1.0, 1.0 }, { 2.0, 2.0, 2.0 } },
      { { 3.0, 3.0, 3.0 }, { 4.0, 4.0, 4.0 } }
    };

    container.Add(entities, SeqExec{});
    EXPECT_EQ(size_t(2), container.GetEntitiesBreadthFirst().size());
  }

  TEST(OrthoTreeManagedAddTest, ContainerAdd_VectorOfGeometry_6D)
  {
    using Container = OrthoTreePointManagedND<6>;
    using Point = PointND<6>;

    auto container = Container();
    container.Init(
      BoundingBoxND<6>{
        {  0.0,  0.0,  0.0,  0.0,  0.0,  0.0 },
        { 10.0, 10.0, 10.0, 10.0, 10.0, 10.0 }
      },
      5,
      2);

    auto const entities = std::vector<Point>{
      { 1.0, 1.0, 1.0, 1.0, 1.0, 1.0 },
      { 3.0, 3.0, 3.0, 3.0, 3.0, 3.0 }
    };

    container.Add(entities, SeqExec{});
    EXPECT_EQ(size_t(2), container.GetEntitiesBreadthFirst().size());
  }

  TEST(OrthoTreeManagedAddTest, ContainerAdd_SpanOfGeometry_12D)
  {
    using Container = OrthoTreePointManagedND<12>;
    using Point = PointND<12>;

    auto container = Container();
    container.Init(
      BoundingBoxND<12>{
        {  0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0,  0.0 },
        { 10.0, 10.0, 10.0, 10.0, 10.0, 10.0, 10.0, 10.0, 10.0, 10.0, 10.0, 10.0 }
      },
      5,
      2);

    auto const entities = std::vector<Point>{
      { 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0 },
      { 3.0, 3.0, 3.0, 3.0, 3.0, 3.0, 3.0, 3.0, 3.0, 3.0, 3.0, 3.0 }
    };

    container.Add(std::span(entities), SeqExec{});
    EXPECT_EQ(size_t(2), container.GetEntitiesBreadthFirst().size());
  }
} // namespace OrthoTreeManagedAddTest

namespace DynamicHashCoreRegressionTests
{
  struct NoOosPointConfig : PointConfiguration<NodeGeometryStorage::MinPoint, true>
  {
    static constexpr bool ALLOW_OUT_OF_SPACE_INSERTION = false;
  };

  using NoOosPointTree =
    OrthoTreeBase<PointEntitySpanAdapter<Point3D>, GeneralGeometryAdapterND<3, BaseGeometryType>, NoOosPointConfig>;
  using NoOosPointMapTree =
    OrthoTreeBase<PointEntityMapAdapter<Point3D>, GeneralGeometryAdapterND<3, BaseGeometryType>, NoOosPointConfig>;

  struct StableIndexPointAdapter : public PointEntitySpanAdapter<Point3D>
  {
    static constexpr EntityIdStrategy ENTITY_ID_STRATEGY = EntityIdStrategy::StableIndex;
  };

  using StableIndexPointTree =
    OrthoTreeBase<StableIndexPointAdapter, GeneralGeometryAdapterND<3, BaseGeometryType>, PointConfiguration<NodeGeometryStorage::MinPoint, true>>;

  TEST(DynamicHashCoreRegressionTests, Create_SmallDataset_ThenMutate)
  {
    std::vector<Point3D> points = {
      { 1.0, 1.0, 1.0 },
      { 2.0, 2.0, 2.0 },
      { 3.0, 3.0, 3.0 },
      { 4.0, 4.0, 4.0 },
      { 5.0, 5.0, 5.0 },
    };

    OctreePoint tree(points, 4, BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } }, 2);
    EXPECT_TRUE(tree.Contains(index_t(0), points));

    Point3D const p5{ 6.0, 6.0, 6.0 };
    points.push_back(p5);
    EXPECT_TRUE(tree.Insert(index_t(5), p5, points));

    Point3D const p2New{ 7.5, 7.5, 7.5 };
    points[2] = p2New;
    EXPECT_TRUE(tree.Update(index_t(2), p2New, points));
    EXPECT_TRUE(tree.Erase(index_t(1)));

    points.erase(points.begin() + 1);
    EXPECT_EQ(size_t(5), tree.GetEntitiesBreadthFirst().size());

    auto const found = tree.RangeSearch(BoundingBox3D{ { 7.0, 7.0, 7.0 }, { 8.0, 8.0, 8.0 } }, points);
    ASSERT_EQ(size_t(1), found.size());
    EXPECT_TRUE(tree.Contains(found[0], points));
  }

  TEST(DynamicHashCoreRegressionTests, Create_OutOfSpaceDenied_ReturnsFalseAndDeallocatesTail)
  {
    auto const domain = BoundingBox3D{
      {  0.0,  0.0,  0.0 },
      { 10.0, 10.0, 10.0 }
    };
    std::vector<Point3D> points = {
      {   1.0,   1.0,   1.0 },
      { 100.0, 100.0, 100.0 },
      {   2.0,   2.0,   2.0 },
      { -50.0, -50.0, -50.0 },
      {   3.0,   3.0,   3.0 },
    };

    NoOosPointTree tree;
    EXPECT_FALSE(tree.Create(points, 4, domain, 2));
    auto const remaining = tree.GetEntitiesBreadthFirst();
    EXPECT_EQ(size_t(3), remaining.size());
    EXPECT_TRUE(tree.Contains(index_t(0), points));
    EXPECT_TRUE(tree.Contains(index_t(2), points));
    EXPECT_TRUE(tree.Contains(index_t(4), points));

    Point3D const extra{ 4.0, 4.0, 4.0 };
    points.push_back(extra);
    EXPECT_TRUE(tree.Insert(index_t(5), extra, points));

    std::vector<Point3D> allOutside = {
      {  50.0,  50.0,  50.0 },
      { -20.0, -20.0, -20.0 },
    };
    NoOosPointTree emptyTree;
    EXPECT_FALSE(emptyTree.Create(allOutside, 4, domain, 2));
    EXPECT_TRUE(emptyTree.GetEntitiesBreadthFirst().empty());
  }

  TEST(DynamicHashCoreRegressionTests, Insert_DefaultOctreeBox_UpdatesLeafMBR)
  {
    OctreeBox tree;
    tree.Init(BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } }, 4);
    EXPECT_EQ(BoxConfiguration<true>::DEFAULT_TARGET_ELEMENT_NUM_IN_NODES, tree.GetMaxElementNum());

    std::vector<BoundingBox3D> boxes = {
      { { 1.0, 2.0, 3.0 }, { 4.0, 5.0, 6.0 } },
    };
    EXPECT_TRUE(tree.Insert(index_t(0), boxes[0], boxes));

    auto const found = tree.RangeSearch(BoundingBox3D{ { 2.0, 3.0, 4.0 }, { 3.0, 4.0, 5.0 } }, boxes, RangeSearchMode::Overlap);
    ASSERT_EQ(size_t(1), found.size());
    EXPECT_EQ(index_t(0), found[0]);
  }

  TEST(DynamicHashCoreRegressionTests, Clear_ResetsChildIndexMemoryReverseMapAndAllowsReuse)
  {
    OctreeBox defaultTree;
    defaultTree.Clear();
    EXPECT_EQ(size_t(0), defaultTree.GetNodeCount());

    std::vector<BoundingBox3D> boxes = {
      { { 0.5, 0.5, 0.5 }, { 1.5, 1.5, 1.5 } },
      { { 2.5, 2.5, 2.5 }, { 3.5, 3.5, 3.5 } },
      { { 5.5, 5.5, 5.5 }, { 6.5, 6.5, 6.5 } },
      { { 7.5, 7.5, 7.5 }, { 8.5, 8.5, 8.5 } },
    };
    OctreeBox tree(boxes, 4, BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } }, 1);
    EXPECT_GT(tree.GetNodeCount(), size_t(1));

    tree.Clear();
    EXPECT_EQ(size_t(1), tree.GetNodeCount());
    EXPECT_FALSE(tree.Contains(index_t(0), boxes));
    EXPECT_FALSE(tree.Erase(index_t(0)));
    EXPECT_TRUE(tree.GetEntitiesBreadthFirst().empty());

    std::vector<BoundingBox3D> newBoxes = {
      { { 4.0, 4.0, 4.0 }, { 4.5, 4.5, 4.5 } },
    };
    EXPECT_TRUE(tree.Insert(index_t(0), newBoxes[0], newBoxes));
    auto const found = tree.RangeSearch(BoundingBox3D{ { 3.9, 3.9, 3.9 }, { 4.6, 4.6, 4.6 } }, newBoxes);
    ASSERT_EQ(size_t(1), found.size());
    EXPECT_EQ(index_t(0), found[0]);
  }

  template<NodeGeometryStorage STORAGE>
  void VerifyMoveForStorage()
  {
    using Tree = OrthoTreeBoxND<3, true, double, true, STORAGE>;
    std::vector<BoundingBox3D> boxes = {
      { { 1.0, 1.0, 1.0 }, { 2.0, 2.0, 2.0 } },
      { { 6.0, 6.0, 6.0 }, { 7.0, 7.0, 7.0 } },
    };
    Tree tree(boxes, 4, BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } }, 1);

    auto const delta = Point3D{ 15.0, -5.0, 2.5 };
    auto const boxBefore = tree.GetBox();
    tree.Move(delta);
    auto const boxAfter = tree.GetBox();

    for (dim_t d = 0; d < 3; ++d)
    {
      EXPECT_NEAR(boxBefore.Min[d] + delta[d], boxAfter.Min[d], 1e-9);
      EXPECT_NEAR(boxBefore.Max[d] + delta[d], boxAfter.Max[d], 1e-9);
    }

    auto movedBoxes = boxes;
    for (auto& b : movedBoxes)
      for (dim_t d = 0; d < 3; ++d)
      {
        b.Min[d] += delta[d];
        b.Max[d] += delta[d];
      }

    auto const queryBox = BoundingBox3D{
      { 15.5, -4.5, 3.0 },
      { 17.5, -2.5, 5.0 }
    };
    auto const found = tree.RangeSearch(queryBox, movedBoxes, RangeSearchMode::Overlap);
    ASSERT_EQ(size_t(1), found.size());
    EXPECT_EQ(index_t(0), found[0]);
  }

  TEST(DynamicHashCoreRegressionTests, Move_AllStorageModes_UpdatesBoundsAndSpaceIndexing)
  {
    VerifyMoveForStorage<NodeGeometryStorage::None>();
    VerifyMoveForStorage<NodeGeometryStorage::MinPoint>();
    VerifyMoveForStorage<NodeGeometryStorage::MBR>();
  }

  TEST(DynamicHashCoreRegressionTests, Update_OutOfSpaceDenied_IsAtomic)
  {
    std::vector<Point3D> points = {
      { 1.0, 1.0, 1.0 },
      { 5.0, 5.0, 5.0 },
    };
    NoOosPointTree tree(points, 4, BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } }, 2);

    Point3D const outside{ 50.0, 50.0, 50.0 };
    EXPECT_FALSE(tree.Update(index_t(0), outside, points));
    EXPECT_TRUE(tree.Contains(index_t(0), points));

    EXPECT_FALSE(tree.Update(index_t(0), points[0], outside, points));
    EXPECT_TRUE(tree.Contains(index_t(0), points));
    EXPECT_EQ(size_t(2), tree.GetEntitiesBreadthFirst().size());
  }

  TEST(DynamicHashCoreRegressionTests, UpdateIndexes_ParallelAndReverseMapSwapChain)
  {
    std::unordered_map<index_t, Point3D> points = {
      { 1, { 1.0, 1.0, 1.0 } },
      { 2, { 2.0, 2.0, 2.0 } },
      { 3, { 6.0, 6.0, 6.0 } },
      { 4, { 7.0, 7.0, 7.0 } },
    };
    OctreePointMap tree(points, 4, BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } }, 1);

    std::unordered_map<index_t, std::optional<index_t>> renameMap = {
      {   1, index_t(2) },
      {   2, index_t(3) },
      {   3, index_t(1) },
      {   4, std::nullopt },
      { 999, index_t(1000) },
    };
    tree.UpdateIndexes(std::move(renameMap), PAR_EXEC);

    std::unordered_map<index_t, Point3D> renamedPoints = {
      { 2, { 1.0, 1.0, 1.0 } },
      { 3, { 2.0, 2.0, 2.0 } },
      { 1, { 6.0, 6.0, 6.0 } },
    };

    EXPECT_TRUE(tree.Contains(index_t(1), renamedPoints));
    EXPECT_TRUE(tree.Contains(index_t(2), renamedPoints));
    EXPECT_TRUE(tree.Contains(index_t(3), renamedPoints));
    EXPECT_FALSE(tree.Contains(index_t(4), renamedPoints));

    auto const near1 = tree.RangeSearch(BoundingBox3D{ { 5.5, 5.5, 5.5 }, { 6.5, 6.5, 6.5 } }, renamedPoints);
    ASSERT_EQ(size_t(1), near1.size());
    EXPECT_EQ(index_t(1), near1[0]);

    EXPECT_TRUE(tree.Erase(index_t(2)));
    EXPECT_FALSE(tree.Contains(index_t(2), renamedPoints));
  }

  TEST(DynamicHashCoreRegressionTests, BulkInsert_FailedEntities_OutOfSpaceDenied)
  {
    std::unordered_map<index_t, Point3D> existing;
    NoOosPointMapTree tree;
    tree.Init(BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } }, 4, 2);

    std::unordered_map<index_t, Point3D> batch = {
      {  1,   { 1.0, 1.0, 1.0 } },
      {  2, { 50.0, 1.0, 1.0 } },
      {  3,   { 2.0, 2.0, 2.0 } },
      { 99, { -5.0, 2.0, 2.0 } },
    };
    existing.insert(batch.begin(), batch.end());

    std::unordered_set<index_t> failed;
    EXPECT_FALSE(tree.Insert(batch, existing, SEQ_EXEC, &failed));
    EXPECT_EQ(size_t(2), failed.size());
    EXPECT_TRUE(failed.contains(2));
    EXPECT_TRUE(failed.contains(99));
    EXPECT_TRUE(tree.Contains(index_t(1), existing));
    EXPECT_TRUE(tree.Contains(index_t(3), existing));
    EXPECT_FALSE(tree.Contains(index_t(2), existing));
  }

  TEST(DynamicHashCoreRegressionTests, BulkInsert_HighDim18D_BitsetRadixPartition)
  {
    constexpr dim_t DIM = 18;
    using Tree18 = OrthoTreePointND<DIM>;
    using Point18 = PointND<DIM>;
    using Box18 = BoundingBoxND<DIM>;

    Box18 domain{};
    domain.Max.fill(10.0);

    Tree18 tree;
    tree.Init(domain, 3, 2);

    constexpr std::size_t N = 300;
    std::vector<Point18> pts(N);
    for (std::size_t i = 0; i < N; ++i)
    {
      for (dim_t d = 0; d < DIM; ++d)
        pts[i][d] = static_cast<double>((i * (d + 1) * 37) % 1000) / 100.0;
    }

    std::vector<Point18> emptyExisting;
    EXPECT_TRUE(tree.Insert(std::span(pts), std::span(emptyExisting)));
    EXPECT_EQ(N, tree.GetEntitiesBreadthFirst().size());
  }

  TEST(DynamicHashCoreRegressionTests, StableIndex_EraseAndContainsWithReverseMap)
  {
    std::vector<Point3D> pts = {
      { 1.0, 1.0, 1.0 },
      { 2.0, 2.0, 2.0 },
      { 6.0, 6.0, 6.0 },
      { 7.0, 7.0, 7.0 },
    };
    StableIndexPointTree tree(pts, 4, BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } }, 2);

    EXPECT_TRUE(tree.Contains(index_t(1), pts));
    EXPECT_TRUE(tree.Erase(index_t(1)));
    EXPECT_FALSE(tree.Contains(index_t(1), pts));
    EXPECT_FALSE(tree.Erase(index_t(1)));

    EXPECT_TRUE(tree.Contains(index_t(0), pts));
    EXPECT_TRUE(tree.Contains(index_t(2), pts));
    EXPECT_TRUE(tree.Contains(index_t(3), pts));
  }

  TEST(DynamicHashCoreRegressionTests, ContainsGeometry_FindsEntityInAncestorNode)
  {
    OctreeBox tree;
    tree.Init(BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 8.0, 8.0, 8.0 } }, 3, 2);

    std::vector<BoundingBox3D> boxes = {
      { { 0.1, 0.1, 0.1 }, { 0.9, 0.9, 0.9 } },
      { { 0.2, 0.2, 0.2 }, { 0.8, 0.8, 0.8 } },
    };

    // Place box 0 into the existing root while deepest leaf does not exist yet,
    // then create the deepest leaf for box 1 so GetNodeIt(boxes[0]) lands on the leaf.
    EXPECT_TRUE(tree.InsertIntoLeaf(index_t(0), boxes[0], InsertionMode::ExistingLeaf));
    EXPECT_TRUE(tree.InsertIntoLeaf(index_t(1), boxes[1], InsertionMode::LowestLeaf));
    EXPECT_TRUE(tree.Contains(boxes[0], boxes));
    EXPECT_TRUE(tree.Contains(boxes[1], boxes));
  }

  TEST(DynamicHashCoreRegressionTests, EntityAdapter_InsertKeyedMoveAndExchangeLvalue)
  {
    using Adapter = PointEntityMapAdapter<Point3D>;
    Adapter::EntityContainer container;

    auto const id = Adapter::Insert(container, std::make_pair(index_t(42), Point3D{ 1.0, 2.0, 3.0 }));
    EXPECT_EQ(index_t(42), id);
    EXPECT_TRUE(Adapter::Contains(std::as_const(container), index_t(42)));

    Adapter::Entity replacement{ index_t(42), Point3D{ 4.0, 5.0, 6.0 } };
    auto const old = Adapter::Exchange(container, index_t(42), replacement);
    EXPECT_DOUBLE_EQ(1.0, old.second[0]);
    EXPECT_DOUBLE_EQ(4.0, replacement.second[0]);
    EXPECT_DOUBLE_EQ(4.0, container.at(index_t(42))[0]);
  }
} // namespace DynamicHashCoreRegressionTests

namespace ManagedRegressionTests
{
  struct StrictPointConfig : PointConfiguration<>
  {
    static constexpr bool ALLOW_OUT_OF_SPACE_INSERTION = false;
  };

  TEST(ManagedRegressionTests, EntityKeyed_Add_AddUnique_BulkAdd_Update_Rollback)
  {
    using KeyedPointCore = OrthoTreeBase<PointEntityMapAdapter<Point3D>, GeneralGeometryAdapterND<3, BaseGeometryType>, StrictPointConfig>;
    using KeyedPointM = OrthoTreeManaged<KeyedPointCore>;

    std::unordered_map<index_t, Point3D> initPts = {
      { 1, { 1.0, 1.0, 1.0 } },
      { 2, { 2.0, 2.0, 2.0 } },
    };
    KeyedPointM tree(std::move(initPts), 3, BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } }, 2);

    // Duplicate key rejected without overwriting existing point
    EXPECT_FALSE(tree.Add(std::make_pair(index_t(1), Point3D{ 9.0, 9.0, 9.0 })).has_value());
    EXPECT_DOUBLE_EQ(1.0, tree.Get(1).second[0]);

    // Out-of-space single Add rolls back m_entities
    EXPECT_FALSE(tree.Add(std::make_pair(index_t(3), Point3D{ 50.0, 50.0, 50.0 })).has_value());
    EXPECT_EQ(size_t(2), tree.GetData().size());

    // AddUnique checks key and geometry tolerance
    EXPECT_FALSE(tree.AddUnique(std::make_pair(index_t(2), Point3D{ 8.0, 8.0, 8.0 })).has_value());
    EXPECT_FALSE(tree.AddUnique(std::make_pair(index_t(4), Point3D{ 1.005, 1.0, 1.0 }), 0.01).has_value());
    auto const addedUnique = tree.AddUnique(std::make_pair(index_t(4), Point3D{ 4.0, 4.0, 4.0 }), 0.01);
    ASSERT_TRUE(addedUnique.has_value());
    EXPECT_EQ(index_t(4), *addedUnique);

    // Bulk Add rejects duplicate keys and out-of-space items while keeping valid ones in sync
    std::vector<std::pair<index_t, Point3D>> batch = {
      {  1,   { 6.0, 6.0, 6.0 } }, // duplicate key (existing)
      {  5,   { 5.0, 5.0, 5.0 } }, // valid
      {  5,   { 7.0, 7.0, 7.0 } }, // duplicate key (within batch)
      {  6, { 99.0, 1.0, 1.0 } }, // out-of-space
    };
    EXPECT_FALSE(tree.Add(batch));
    EXPECT_TRUE(tree.GetData().contains(5));
    EXPECT_TRUE(tree.GetCore().Contains(index_t(5), tree.GetData()));
    EXPECT_FALSE(tree.GetData().contains(6));
    EXPECT_DOUBLE_EQ(5.0, tree.Get(5).second[0]);

    // Update: missing key fails, out-of-space fails and rolls back oldEntity
    EXPECT_FALSE(tree.Update(std::make_pair(index_t(999), Point3D{ 3.0, 3.0, 3.0 })));
    EXPECT_FALSE(tree.Update(std::make_pair(index_t(5), Point3D{ 99.0, 1.0, 1.0 })));
    EXPECT_DOUBLE_EQ(5.0, tree.Get(5).second[0]);
    EXPECT_TRUE(tree.GetCore().Contains(index_t(5), tree.GetData()));
  }

  TEST(ManagedRegressionTests, CreateWithBoxSpace_OutOfSpace_SyncsContiguousAndKeyed)
  {
    using StrictPointCore = OrthoTreeBase<PointEntitySpanAdapter<Point3D>, GeneralGeometryAdapterND<3, BaseGeometryType>, StrictPointConfig>;
    using StrictPointM = OrthoTreeManaged<StrictPointCore>;

    std::vector<Point3D> pts = {
      { 1.0, 1.0, 1.0 },
      { 50.0, 50.0, 50.0 },
      { 2.0, 2.0, 2.0 },
    };
    StrictPointM managed(pts, 3, BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } }, 2);
    EXPECT_EQ(size_t(2), managed.GetData().size());
    EXPECT_EQ(size_t(2), managed.GetCore().GetEntitiesBreadthFirst().size());
    EXPECT_TRUE((AreContainersItemsEqual(
      managed.RangeSearch(BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } }),
      std::vector<EntityID>{ 0, 1 })));

    using StrictKeyedCore = OrthoTreeBase<PointEntityMapAdapter<Point3D>, GeneralGeometryAdapterND<3, BaseGeometryType>, StrictPointConfig>;
    using StrictKeyedM = OrthoTreeManaged<StrictKeyedCore>;

    std::unordered_map<index_t, Point3D> keyed = {
      { 10, { 1.0, 1.0, 1.0 } },
      { 20, { 50.0, 50.0, 50.0 } },
      { 30, { 2.0, 2.0, 2.0 } },
    };
    StrictKeyedM managedKeyed(std::move(keyed), 3, BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } }, 2);
    EXPECT_EQ(size_t(2), managedKeyed.GetData().size());
    EXPECT_FALSE(managedKeyed.GetData().contains(20));
    EXPECT_TRUE(managedKeyed.GetData().contains(10));
    EXPECT_TRUE(managedKeyed.GetData().contains(30));
  }

  TEST(ManagedRegressionTests, StaticBVHManaged_GetAndClear)
  {
    std::vector<Point3D> pts = {
      { 0.0, 0.0, 0.0 },
      { 1.0, 1.0, 1.0 },
      { 2.0, 2.0, 2.0 },
    };
    StaticBVHPoint3DM bvh(pts, 1);

    auto const& p1 = bvh.Get(1);
    EXPECT_DOUBLE_EQ(1.0, p1[0]);

    bvh.Clear();
    EXPECT_TRUE(bvh.GetData().empty());
    EXPECT_EQ(size_t(0), bvh.GetCore().GetNodeCount());
  }

  TEST(ManagedRegressionTests, HighDim16D_ManagedMove)
  {
    constexpr dim_t DIM = 16;
    using Point16 = PointND<DIM>;
    using Box16 = BoundingBoxND<DIM>;
    using Tree16M = OrthoTreeManaged<OrthoTreePointND<DIM>>;

    std::vector<Point16> pts(2);
    pts[0].fill(1.0);
    pts[1].fill(2.0);
    Box16 domain{};
    domain.Max.fill(10.0);

    Tree16M managed(pts, 3, domain, 1);
    Point16 delta{};
    delta.fill(3.0);
    managed.Move(delta);
    EXPECT_DOUBLE_EQ(4.0, managed.Get(0)[0]);
    EXPECT_DOUBLE_EQ(5.0, managed.Get(1)[0]);

    Box16 searchBox{};
    searchBox.Min.fill(3.5);
    searchBox.Max.fill(4.5);
    EXPECT_EQ((std::vector<EntityID>{ 0 }), managed.RangeSearch(searchBox));
  }

  TEST(ManagedRegressionTests, Aliases_CompileAndInstantiate)
  {
    DualtreePointMap dualMap;
    EXPECT_EQ(size_t(0), dualMap.GetNodeCount());

    HexatreePointM hexaPtM;
    EXPECT_TRUE(hexaPtM.GetData().empty());

    StaticHexatreeBoxM staticHexaBoxM;
    EXPECT_TRUE(staticHexaBoxM.GetData().empty());

    QuadtreeBoxUDMap<BoxEntityMapAdapter<BoundingBox2D>> udMap;
    StaticQuadtreeBoxUDMap<BoxEntityMapAdapter<BoundingBox2D>> staticUdMap;
    EXPECT_EQ(size_t(0), udMap.GetNodeCount());
    EXPECT_EQ(size_t(0), staticUdMap.GetNodeCount());

    StaticBVHPointManagedND<3, double, true> bvhM;
    EXPECT_TRUE(bvhM.GetData().empty());
  }

  TEST(ManagedRegressionTests, LooseBoxTree_NonDefaultLooseFactor_FlatAxisDomain)
  {
    using LooseTree = OrthoTreeBase<BoxEntitySpanAdapter<BoundingBox2D>, GeneralGeometryAdapterND<2, double>, Configuration<1.5, NodeGeometryStorage::MBR>>;

    std::vector<BoundingBox2D> const boxes = {
      { { 0.1, 5.0 }, { 0.2, 5.0 } },
      { { 2.5, 5.0 }, { 2.6, 5.0 } },
      { { 5.5, 5.0 }, { 5.6, 5.0 } },
      { { 8.5, 5.0 }, { 8.6, 5.0 } },
    };
    BoundingBox2D const domain{ { 0.0, 5.0 }, { 10.0, 5.0 } };
    LooseTree tree(boxes, 4, domain, 1);

    EXPECT_GT(tree.GetNodeCount(), size_t(1));
    auto const hits = tree.RangeSearch(BoundingBox2D{ { 2.4, 4.9 }, { 2.7, 5.1 } }, boxes);
    EXPECT_EQ((std::vector<EntityID>{ 1 }), hits);
  }
} // namespace ManagedRegressionTests
