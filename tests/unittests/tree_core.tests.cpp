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

  TEST(DynamicHashCoreRegressionTests, BatchUpdate_Points_AllOverloads_SparseIdAndFullSync)
  {
    auto const domain = BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } };
    std::vector<Point3D> points = {
      { 1.0, 1.0, 1.0 },
      { 2.0, 2.0, 2.0 },
      { 3.0, 3.0, 3.0 },
      { 7.0, 7.0, 7.0 },
      { 8.0, 8.0, 8.0 },
      { 9.0, 9.0, 9.0 },
    };

    OctreePoint tree(points, 4, domain, 2);

    // 1. Sparse [EntityID, Geometry] update before mutating `points`
    std::vector<std::pair<index_t, Point3D>> sparseUpdates = {
      { 0, { 8.5, 8.5, 8.5 } },
      { 4, { 1.5, 1.5, 1.5 } },
    };
    EXPECT_TRUE(tree.Update(sparseUpdates, points));
    points[0] = { 8.5, 8.5, 8.5 };
    points[4] = { 1.5, 1.5, 1.5 };

    EXPECT_EQ(size_t(6), tree.GetEntitiesBreadthFirst().size());
    EXPECT_EQ((std::vector<index_t>{ 4 }), tree.RangeSearch(BoundingBox3D{ { 1.2, 1.2, 1.2 }, { 1.8, 1.8, 1.8 } }, points));
    EXPECT_EQ((std::vector<index_t>{ 0 }), tree.RangeSearch(BoundingBox3D{ { 8.2, 8.2, 8.2 }, { 8.8, 8.8, 8.8 } }, points));

    // 2. EntityID-range update with already-mutated `points`
    points[1] = { 9.2, 1.2, 1.2 };
    points[5] = { 0.8, 9.2, 9.2 };
    std::vector<index_t> changedIDs = { 1, 5, 1 }; // duplicate ID deduplicated
    EXPECT_TRUE(tree.Update(changedIDs, points));
    EXPECT_EQ((std::vector<index_t>{ 1 }), tree.RangeSearch(BoundingBox3D{ { 9.0, 1.0, 1.0 }, { 9.5, 1.5, 1.5 } }, points));
    EXPECT_EQ((std::vector<index_t>{ 5 }), tree.RangeSearch(BoundingBox3D{ { 0.5, 9.0, 9.0 }, { 1.0, 9.5, 9.5 } }, points));

    // 3. Full contiguous span + existingEntities
    std::vector<Point3D> nextPoints = points;
    nextPoints[2] = { 6.5, 2.5, 2.5 };
    nextPoints[3] = { 2.5, 6.5, 6.5 };
    EXPECT_TRUE(tree.Update(std::span<Point3D const>(nextPoints), points));
    points = nextPoints;
    EXPECT_EQ((std::vector<index_t>{ 2 }), tree.RangeSearch(BoundingBox3D{ { 6.2, 2.2, 2.2 }, { 6.8, 2.8, 2.8 } }, points));
    EXPECT_EQ((std::vector<index_t>{ 3 }), tree.RangeSearch(BoundingBox3D{ { 2.2, 6.2, 6.2 }, { 2.8, 6.8, 6.8 } }, points));

    // 4. Full-dataset in-place sync (pass mutated `points` as both updatedEntities and existingEntities)
    for (auto& pt : points)
    {
      pt[0] = 10.0 - pt[0];
      pt[1] = 10.0 - pt[1];
      pt[2] = 10.0 - pt[2];
    }
    EXPECT_TRUE(tree.Update(points, points));
    EXPECT_EQ(size_t(6), tree.GetEntitiesBreadthFirst().size());
    for (index_t i = 0; i < index_t(points.size()); ++i)
    {
      auto const found = tree.PickSearch(points[i], points, 1e-6);
      ASSERT_EQ(size_t(1), found.size());
      EXPECT_EQ(i, found[0]);
    }
  }

  TEST(DynamicHashCoreRegressionTests, BatchUpdate_2D_ContiguousAndPairDisambiguation)
  {
    auto const domain = BoundingBox2D{ { 0.0, 0.0 }, { 10.0, 10.0 } };

    // Point2D is std::array<double, 2> (structured-bindable!) — verify unambiguous overload dispatch
    std::vector<Point2D> pts = {
      { 1.0, 1.0 },
      { 8.0, 8.0 },
      { 2.0, 8.0 },
    };
    QuadtreePoint ptTree(pts, 4, domain, 1);

    std::vector<Point2D> movedPts = {
      { 9.0, 1.0 },
      { 1.0, 9.0 },
      { 5.0, 5.0 },
    };
    EXPECT_TRUE(ptTree.Update(movedPts, pts));
    pts = movedPts;
    EXPECT_EQ((std::vector<index_t>{ 0 }), ptTree.PickSearch(Point2D{ 9.0, 1.0 }, pts, 1e-6));

    std::vector<std::pair<index_t, Point2D>> ptPairs = {
      { 2, { 7.0, 3.0 } },
    };
    EXPECT_TRUE(ptTree.Update(ptPairs, pts));
    pts[2] = { 7.0, 3.0 };
    EXPECT_EQ((std::vector<index_t>{ 2 }), ptTree.PickSearch(Point2D{ 7.0, 3.0 }, pts, 1e-6));

    // BoundingBox2D is a 2-field aggregate (structured-bindable!) — verify unambiguous overload dispatch
    std::vector<BoundingBox2D> boxes = {
      { { 0.5, 0.5 }, { 1.5, 1.5 } },
      { { 8.0, 8.0 }, { 9.0, 9.0 } },
    };
    QuadtreeBox boxTree(boxes, 4, domain, 1);

    std::vector<BoundingBox2D> movedBoxes = {
      { { 4.0, 4.0 }, { 4.5, 4.5 } },
      { { 6.0, 6.0 }, { 6.5, 6.5 } },
    };
    EXPECT_TRUE(boxTree.Update(movedBoxes, boxes));
    boxes = movedBoxes;
    EXPECT_EQ((std::vector<index_t>{ 0 }), boxTree.RangeSearch(BoundingBox2D{ { 3.9, 3.9 }, { 4.6, 4.6 } }, boxes));
    EXPECT_EQ((std::vector<index_t>{ 1 }), boxTree.RangeSearch(BoundingBox2D{ { 5.9, 5.9 }, { 6.6, 6.6 } }, boxes));
  }

  TEST(DynamicHashCoreRegressionTests, BatchUpdate_Boxes_MBRTightening_AndSplitNodeDescent)
  {
    auto const domain = BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 16.0, 16.0, 16.0 } };
    std::vector<BoundingBox3D> boxes = {
      { { 0.5, 0.5, 0.5 }, { 1.5, 1.5, 1.5 } },
      { { 1.0, 1.0, 1.0 }, { 2.0, 2.0, 2.0 } },
      { { 13.0, 13.0, 13.0 }, { 15.5, 15.5, 15.5 } },
      { { 2.0, 2.0, 2.0 }, { 14.0, 14.0, 14.0 } }, // Large box stuck near root/internal split node
    };

    OctreeBox tree(boxes, 4, domain, 1);
    auto const rootBefore = tree.GetNodeBox(tree.GetRootNodeValue());
    EXPECT_NEAR(0.5, rootBefore.Min[0], 1e-9);
    EXPECT_NEAR(15.5, rootBefore.Max[0], 1e-9);

    auto const largeBoxNodeBefore = tree.Find(index_t(3));
    auto const largeBoxDepthBefore = OctreeBox::SI::GetDepthID(largeBoxNodeBefore);

    // Pull box 2 inward and shrink box 3 so it fits deeply in a child cell
    std::vector<std::pair<index_t, BoundingBox3D>> updates = {
      { 2, { { 4.0, 4.0, 4.0 }, { 5.0, 5.0, 5.0 } } },
      { 3, { { 6.1, 6.1, 6.1 }, { 6.4, 6.4, 6.4 } } },
    };
    EXPECT_TRUE(tree.Update(updates, boxes));
    boxes[2] = updates[0].second;
    boxes[3] = updates[1].second;

    // Root MBR must tighten tightly to [0.5, 6.4]
    auto const rootAfter = tree.GetNodeBox(tree.GetRootNodeValue());
    for (dim_t d = 0; d < 3; ++d)
    {
      EXPECT_NEAR(0.5, rootAfter.Min[d], 1e-9);
      EXPECT_NEAR(6.4, rootAfter.Max[d], 1e-9);
    }

    // Shrunk box 3 should descend out of the split ancestor into a deeper child node
    auto const largeBoxNodeAfter = tree.Find(index_t(3));
    EXPECT_GT(OctreeBox::SI::GetDepthID(largeBoxNodeAfter), largeBoxDepthBefore);

    // Old far region should yield no hits; new positions should be found
    EXPECT_TRUE(tree.RangeSearch(BoundingBox3D{ { 12.0, 12.0, 12.0 }, { 16.0, 16.0, 16.0 } }, boxes, RangeSearchMode::Overlap).empty());
    EXPECT_EQ((std::vector<index_t>{ 2 }), tree.RangeSearch(BoundingBox3D{ { 3.9, 3.9, 3.9 }, { 5.1, 5.1, 5.1 } }, boxes, RangeSearchMode::Inside));
    EXPECT_EQ((std::vector<index_t>{ 3 }), tree.RangeSearch(BoundingBox3D{ { 6.0, 6.0, 6.0 }, { 6.5, 6.5, 6.5 } }, boxes, RangeSearchMode::Inside));
  }

  TEST(DynamicHashCoreRegressionTests, BatchUpdate_SameNodeFastPath_AndEmptyNodePruning)
  {
    auto const domain = BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 16.0, 16.0, 16.0 } };
    std::vector<Point3D> points = {
      { 0.5, 0.5, 0.5 },
      { 0.6, 0.6, 0.6 },
      { 14.5, 14.5, 14.5 },
      { 14.6, 14.6, 14.6 },
    };

    OctreePoint tree(points, 4, domain, 2);
    auto const node0Before = tree.Find(index_t(0));
    auto const node2Before = tree.Find(index_t(2));
    auto const nodeCountBefore = tree.GetNodeCount();
    EXPECT_GT(nodeCountBefore, size_t(2));

    // Tiny displacement inside same leaf -> exact same NodeID
    points[0] = { 0.51, 0.51, 0.51 };
    EXPECT_TRUE(tree.Update(std::vector<index_t>{ 0 }, points));
    EXPECT_EQ(node0Before, tree.Find(index_t(0)));
    EXPECT_EQ(nodeCountBefore, tree.GetNodeCount());

    // Move points 2 & 3 into the same region as 0 & 1 -> old branch is pruned
    points[2] = { 0.55, 0.55, 0.55 };
    points[3] = { 0.58, 0.58, 0.58 };
    EXPECT_TRUE(tree.Update(std::vector<index_t>{ 2, 3 }, points));
    EXPECT_FALSE(tree.HasNode(node2Before));
    EXPECT_EQ(size_t(4), tree.GetEntitiesBreadthFirst().size());
    EXPECT_TRUE(tree.RangeSearch(BoundingBox3D{ { 10.0, 10.0, 10.0 }, { 16.0, 16.0, 16.0 } }, points).empty());
  }

  TEST(DynamicHashCoreRegressionTests, BatchUpdate_OutOfSpaceDenied_MissingIDs_AndLastWriteWins)
  {
    auto const domain = BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } };

    // Empty/uninitialized tree handles empty vs non-empty batches safely
    {
      NoOosPointTree emptyTree;
      std::vector<Point3D> emptyPts;
      EXPECT_TRUE(emptyTree.Update(std::vector<std::pair<index_t, Point3D>>{}, emptyPts));

      std::vector<std::pair<index_t, Point3D>> oneUpdate = { { 0, { 1.0, 1.0, 1.0 } } };
      auto const emptyRes = emptyTree.Update(oneUpdate, emptyPts, SEQ_EXEC);
      EXPECT_FALSE(emptyRes);
      EXPECT_FALSE(emptyRes.IsSuccess());
      EXPECT_EQ(size_t(1), emptyRes.failedEntities.size());
      EXPECT_TRUE(emptyRes.failedEntities.contains(0));
    }

    // ContiguousIndex: best-effort per entity
    {
      std::vector<Point3D> pts = {
        { 1.0, 1.0, 1.0 },
        { 2.0, 2.0, 2.0 },
        { 3.0, 3.0, 3.0 },
        { 4.0, 4.0, 4.0 },
      };
      NoOosPointTree tree(pts, 4, domain, 2);

      std::vector<std::pair<index_t, Point3D>> batch = {
        {  0,  { 8.0, 8.0, 8.0 } }, // valid
        {  1, { 50.0, 1.0, 1.0 } }, // out-of-space -> fails
        {  2,  { 7.0, 7.0, 7.0 } }, // valid then overwritten by OoS -> fails (last-write-wins)
        {  2, { -5.0, 1.0, 1.0 } },
        {  3, { 99.0, 1.0, 1.0 } }, // OoS then overwritten by valid -> succeeds (last-write-wins)
        {  3,  { 9.0, 9.0, 9.0 } },
        { 42,  { 5.0, 5.0, 5.0 } }, // missing ID -> fails
      };

      auto const res = tree.Update(batch, pts, SEQ_EXEC);
      EXPECT_FALSE(res);
      EXPECT_EQ(size_t(3), res.failedEntities.size());
      EXPECT_TRUE(res.failedEntities.contains(1));
      EXPECT_TRUE(res.failedEntities.contains(2));
      EXPECT_TRUE(res.failedEntities.contains(42));
      EXPECT_FALSE(res.failedEntities.contains(0));
      EXPECT_FALSE(res.failedEntities.contains(3));

      // Commit succeeded updates to `pts`; failed entries remain at their old positions
      pts[0] = { 8.0, 8.0, 8.0 };
      pts[3] = { 9.0, 9.0, 9.0 };

      EXPECT_EQ(size_t(4), tree.GetEntitiesBreadthFirst().size());
      EXPECT_EQ((std::vector<index_t>{ 0 }), tree.PickSearch(pts[0], pts, 1e-6));
      EXPECT_EQ((std::vector<index_t>{ 1 }), tree.PickSearch(pts[1], pts, 1e-6));
      EXPECT_EQ((std::vector<index_t>{ 2 }), tree.PickSearch(pts[2], pts, 1e-6));
      EXPECT_EQ((std::vector<index_t>{ 3 }), tree.PickSearch(pts[3], pts, 1e-6));
    }

    // EntityKeyed: best-effort per entity
    {
      std::unordered_map<index_t, Point3D> pts = {
        { 10, { 1.0, 1.0, 1.0 } },
        { 20, { 2.0, 2.0, 2.0 } },
        { 30, { 3.0, 3.0, 3.0 } },
      };
      NoOosPointMapTree tree(pts, 4, domain, 2);

      std::vector<std::pair<index_t, Point3D>> batch = {
        {  10,  { 7.5, 7.5, 7.5 } },
        {  20, { 50.0, 2.0, 2.0 } }, // OoS
        { 999,  { 4.0, 4.0, 4.0 } }, // missing
      };
      auto const res = tree.Update(batch, pts, SEQ_EXEC);
      EXPECT_FALSE(res);
      EXPECT_EQ(size_t(2), res.failedEntities.size());
      EXPECT_TRUE(res.failedEntities.contains(20));
      EXPECT_TRUE(res.failedEntities.contains(999));

      pts[10] = { 7.5, 7.5, 7.5 };
      EXPECT_EQ((std::vector<index_t>{ 10 }), tree.PickSearch(pts[10], pts, 1e-6));
      EXPECT_EQ((std::vector<index_t>{ 20 }), tree.PickSearch(pts[20], pts, 1e-6));
      EXPECT_EQ((std::vector<index_t>{ 30 }), tree.PickSearch(pts[30], pts, 1e-6));
    }
  }

  template<NodeGeometryStorage STORAGE>
  void VerifyBatchUpdateRootBoxOutOfSpace()
  {
    using Tree = OrthoTreePointND<3, double, true, STORAGE>;
    auto const domain = BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } };
    std::vector<Point3D> pts = {
      { 1.0, 1.0, 1.0 },
      { 2.0, 2.0, 2.0 },
      { 8.0, 8.0, 8.0 },
      { 9.0, 9.0, 9.0 },
    };
    Tree tree(pts, 4, domain, 1);

    // Move point 0 far outside nominal domain -> root box expands
    pts[0] = { 25.0, -5.0, 30.0 };
    EXPECT_TRUE(tree.Update(std::vector<index_t>{ 0 }, pts));
    auto const expandedBox = tree.GetBox();
    EXPECT_LE(expandedBox.Min[1], -5.0 + 1e-9);
    EXPECT_GE(expandedBox.Max[0], 25.0 - 1e-9);
    EXPECT_GE(expandedBox.Max[2], 30.0 - 1e-9);
    EXPECT_EQ((std::vector<index_t>{ 0 }), tree.RangeSearch(BoundingBox3D{ { 24.0, -6.0, 29.0 }, { 26.0, -4.0, 31.0 } }, pts));

    // Move point 0 back inside nominal domain -> root box tightens back to nominal domain
    pts[0] = { 5.0, 5.0, 5.0 };
    EXPECT_TRUE(tree.Update(std::vector<index_t>{ 0 }, pts));
    auto const tightenedBox = tree.GetBox();
    for (dim_t d = 0; d < 3; ++d)
    {
      EXPECT_NEAR(0.0, tightenedBox.Min[d], 1e-9);
      EXPECT_NEAR(10.0, tightenedBox.Max[d], 1e-9);
    }
    EXPECT_EQ((std::vector<index_t>{ 0 }), tree.PickSearch(pts[0], pts, 1e-6));
  }

  TEST(DynamicHashCoreRegressionTests, BatchUpdate_OutOfSpaceAllowed_RootBoxExpandAndTighten)
  {
    VerifyBatchUpdateRootBoxOutOfSpace<NodeGeometryStorage::None>();
    VerifyBatchUpdateRootBoxOutOfSpace<NodeGeometryStorage::MinPoint>();
  }

  TEST(DynamicHashCoreRegressionTests, BatchUpdate_NoReverseMapping_SinglePassScanFallback)
  {
    using NoRevMapMbrPointTree = OrthoTreeBase<
      PointEntitySpanAdapter<Point3D>,
      GeneralGeometryAdapterND<3, BaseGeometryType>,
      PointConfiguration<NodeGeometryStorage::MBR, false>>;

    auto const domain = BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } };
    std::vector<Point3D> pts = {
      { 0.5, 0.5, 0.5 },
      { 2.0, 2.0, 2.0 },
      { 8.0, 8.0, 8.0 },
      { 9.5, 9.5, 9.5 },
    };
    NoRevMapMbrPointTree tree(pts, 4, domain, 1);

    // Sparse update with missing ID
    std::vector<std::pair<index_t, Point3D>> updates = {
      {  0, { 3.0, 3.0, 3.0 } },
      {  3, { 6.0, 6.0, 6.0 } },
      { 77, { 5.0, 5.0, 5.0 } },
    };
    auto const res = tree.Update(updates, pts, SEQ_EXEC);
    EXPECT_FALSE(res);
    EXPECT_EQ(size_t(1), res.failedEntities.size());
    EXPECT_TRUE(res.failedEntities.contains(77));

    pts[0] = { 3.0, 3.0, 3.0 };
    pts[3] = { 6.0, 6.0, 6.0 };

    // Root MBR tightened from [0.5, 9.5] to [2.0, 8.0]
    auto const rootMbr = tree.GetNodeBox(tree.GetRootNodeValue());
    for (dim_t d = 0; d < 3; ++d)
    {
      EXPECT_NEAR(2.0, rootMbr.Min[d], 1e-9);
      EXPECT_NEAR(8.0, rootMbr.Max[d], 1e-9);
    }

    // ID-range update without reverse mapping
    pts[2] = { 4.0, 4.0, 4.0 };
    EXPECT_TRUE(tree.Update(std::vector<index_t>{ 2 }, pts));
    EXPECT_EQ((std::vector<index_t>{ 2 }), tree.PickSearch(pts[2], pts, 1e-6));

    // Full contiguous update without reverse mapping
    pts[1] = { 5.0, 5.0, 5.0 };
    EXPECT_TRUE(tree.Update(pts, pts));
    for (index_t i = 0; i < index_t(pts.size()); ++i)
      EXPECT_EQ((std::vector<index_t>{ i }), tree.PickSearch(pts[i], pts, 1e-6));
  }

  TEST(DynamicHashCoreRegressionTests, BatchUpdate_StableIndex_WithErasedHoles)
  {
    auto const domain = BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } };
    std::vector<Point3D> pts = {
      { 1.0, 1.0, 1.0 },
      { 2.0, 2.0, 2.0 },
      { 6.0, 6.0, 6.0 },
      { 7.0, 7.0, 7.0 },
    };
    StableIndexPointTree tree(pts, 4, domain, 2);
    ASSERT_TRUE(tree.Erase(index_t(1)));

    pts[0] = { 8.5, 8.5, 8.5 };
    pts[2] = { 1.5, 1.5, 1.5 };
    auto const res = tree.Update(std::vector<index_t>{ 0, 1, 2 }, pts, SEQ_EXEC);
    EXPECT_FALSE(res);
    EXPECT_EQ(size_t(1), res.failedEntities.size());
    EXPECT_TRUE(res.failedEntities.contains(1));
    EXPECT_EQ(size_t(3), tree.GetEntitiesBreadthFirst().size());
    EXPECT_EQ((std::vector<index_t>{ 0 }), tree.PickSearch(pts[0], pts, 1e-6));
    EXPECT_EQ((std::vector<index_t>{ 2 }), tree.PickSearch(pts[2], pts, 1e-6));
    EXPECT_EQ((std::vector<index_t>{ 3 }), tree.PickSearch(pts[3], pts, 1e-6));
  }

  TEST(DynamicHashCoreRegressionTests, BatchUpdate_LargeBatch_RadixPartition_ParallelAnd18D)
  {
    // 3D large batch (> kSortThreshold = 1024) with PAR_EXEC
    {
      constexpr std::size_t N = 2500;
      auto const domain = BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 100.0, 100.0, 100.0 } };
      std::vector<Point3D> pts(N);
      for (std::size_t i = 0; i < N; ++i)
      {
        pts[i] = {
          static_cast<double>((i * 73) % 990) / 10.0 + 0.5,
          static_cast<double>((i * 151) % 990) / 10.0 + 0.5,
          static_cast<double>((i * 283) % 990) / 10.0 + 0.5,
        };
      }

      OctreePoint tree(pts, 6, domain, 8, PAR_EXEC);
      ASSERT_EQ(N, tree.GetEntitiesBreadthFirst().size());

      // Move 60% of entities across the domain, keep 40% stationary/slightly displaced
      std::vector<Point3D> updatedPts = pts;
      for (std::size_t i = 0; i < N; ++i)
      {
        if (i % 5 < 3)
        {
          updatedPts[i] = {
            99.5 - pts[i][0],
            99.5 - pts[i][1],
            99.5 - pts[i][2],
          };
        }
      }

      EXPECT_TRUE(tree.Update(updatedPts, pts, PAR_EXEC));
      pts = std::move(updatedPts);
      EXPECT_EQ(N, tree.GetEntitiesBreadthFirst().size());

      for (std::size_t i = 0; i < N; i += 25)
      {
        auto const hits = tree.PickSearch(pts[i], pts, 1e-6);
        EXPECT_NE(std::ranges::find(hits, static_cast<index_t>(i)), hits.end());
      }
    }

    // High-D (18D non-linear bitset tree) batch update
    {
      constexpr dim_t DIM = 18;
      using Tree18 = OrthoTreePointND<DIM>;
      using Point18 = PointND<DIM>;
      using Box18 = BoundingBoxND<DIM>;

      Box18 domain{};
      domain.Max.fill(10.0);

      constexpr std::size_t N = 120;
      std::vector<Point18> pts(N);
      for (std::size_t i = 0; i < N; ++i)
        for (dim_t d = 0; d < DIM; ++d)
          pts[i][d] = static_cast<double>((i * (d + 1) * 37) % 1000) / 100.0;

      Tree18 tree(pts, 3, domain, 2);
      for (std::size_t i = 0; i < N; i += 2)
        for (dim_t d = 0; d < DIM; ++d)
          pts[i][d] = 10.0 - pts[i][d];

      EXPECT_TRUE(tree.Update(pts, pts));
      EXPECT_EQ(N, tree.GetEntitiesBreadthFirst().size());
      for (std::size_t i = 0; i < N; i += 10)
      {
        auto const hits = tree.PickSearch(pts[i], pts, 1e-6);
        EXPECT_NE(std::ranges::find(hits, static_cast<index_t>(i)), hits.end());
      }
    }
  }

  template<typename TRange>
  concept CanBatchUpdateOctreePoint = requires(OctreePoint& t, TRange const& r, std::vector<Point3D> const& pts) { t.Update(r, pts); };

  struct BatchUpdateUnrelated3Field
  {
    int a;
    int b;
    int c;
  };
  struct BatchUpdateThreeWithExtra
  {
    index_t id;
    Point3D pos;
    int flag = 0;
  };
  struct BatchUpdateChangeReport
  {
    index_t id;
    Point3D newPos;
  };

  TEST(DynamicHashCoreRegressionTests, BatchUpdate_SFINAE_TupleAndUnrelatedAggregates)
  {
    // SFINAE-safe constraint checks: unrelated/3-field aggregates and mismatched pairs cleanly fail substitution (no hard error)
    static_assert(!CanBatchUpdateOctreePoint<std::vector<BatchUpdateUnrelated3Field>>);
    static_assert(!CanBatchUpdateOctreePoint<std::vector<BatchUpdateThreeWithExtra>>);
    static_assert(!CanBatchUpdateOctreePoint<std::vector<std::pair<std::string, int>>>);
    static_assert(CanBatchUpdateOctreePoint<std::vector<std::tuple<index_t, Point3D>>>);
    static_assert(CanBatchUpdateOctreePoint<std::vector<BatchUpdateChangeReport>>);
    static_assert(CanBatchUpdateOctreePoint<std::array<Point3D, 2>>);

    auto const domain = BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } };
    std::vector<Point3D> pts = {
      { 1.0, 1.0, 1.0 },
      { 8.0, 8.0, 8.0 },
    };
    OctreePoint tree(pts, 4, domain, 1);

    // 2-element std::tuple
    std::vector<std::tuple<index_t, Point3D>> tupleUpdates = {
      { 0, { 7.5, 7.5, 7.5 } },
      { 1, { 2.5, 2.5, 2.5 } },
    };
    EXPECT_TRUE(tree.Update(tupleUpdates, pts));
    pts[0] = std::get<1>(tupleUpdates[0]);
    pts[1] = std::get<1>(tupleUpdates[1]);
    EXPECT_EQ((std::vector<index_t>{ 0 }), tree.PickSearch(pts[0], pts, 1e-6));
    EXPECT_EQ((std::vector<index_t>{ 1 }), tree.PickSearch(pts[1], pts, 1e-6));

    // Custom structured-bindable 2-field aggregate struct
    std::vector<BatchUpdateChangeReport> structUpdates = {
      { 0, { 3.5, 3.5, 3.5 } },
    };
    EXPECT_TRUE(tree.Update(structUpdates, pts));
    pts[0] = structUpdates[0].newPos;
    EXPECT_EQ((std::vector<index_t>{ 0 }), tree.PickSearch(pts[0], pts, 1e-6));

    // Fixed-size std::array of geometries
    std::array<Point3D, 2> arrayUpdates = {
      Point3D{ 6.0, 6.0, 6.0 },
      Point3D{ 4.0, 4.0, 4.0 },
    };
    EXPECT_TRUE(tree.Update(arrayUpdates, pts));
    pts.assign(arrayUpdates.begin(), arrayUpdates.end());
    EXPECT_EQ((std::vector<index_t>{ 0 }), tree.PickSearch(pts[0], pts, 1e-6));
    EXPECT_EQ((std::vector<index_t>{ 1 }), tree.PickSearch(pts[1], pts, 1e-6));
  }

  struct BatchUpdateRigidPoint2D
  {
    double x;
    double y;
    BatchUpdateRigidPoint2D() = delete;
    constexpr BatchUpdateRigidPoint2D(double xIn, double yIn) noexcept
    : x(xIn)
    , y(yIn)
    {}
  };
  struct BatchUpdateRigidBox2D
  {
    BatchUpdateRigidPoint2D Min;
    BatchUpdateRigidPoint2D Max;
    BatchUpdateRigidBox2D() = delete;
    constexpr BatchUpdateRigidBox2D(BatchUpdateRigidPoint2D minPt, BatchUpdateRigidPoint2D maxPt) noexcept
    : Min(minPt)
    , Max(maxPt)
    {}
  };
  struct BatchUpdateRigidRay2D
  {
    BatchUpdateRigidPoint2D Origin;
    BatchUpdateRigidPoint2D Direction;
  };
  struct BatchUpdateRigidPlane2D
  {
    double OrigoDistance;
    BatchUpdateRigidPoint2D Normal;
  };
  struct BatchUpdateRigidBaseGA
  {
    using Scalar = double;
    using FloatScalar = double;
    using Vector = BatchUpdateRigidPoint2D;
    using Box = BatchUpdateRigidBox2D;
    using Ray = BatchUpdateRigidRay2D;
    using Plane = BatchUpdateRigidPlane2D;

    static constexpr dim_t DIMENSION_NO = 2;
    static constexpr FloatScalar BASE_TOLERANCE = 1e-9;

    static constexpr Vector MakePoint() noexcept { return BatchUpdateRigidPoint2D(0.0, 0.0); }
    static constexpr Box MakeBox() noexcept { return BatchUpdateRigidBox2D(BatchUpdateRigidPoint2D(0.0, 0.0), BatchUpdateRigidPoint2D(0.0, 0.0)); }
    static constexpr Scalar GetPointC(Vector const& pt, dim_t d) noexcept { return d == 0 ? pt.x : pt.y; }
    static constexpr void SetPointC(Vector& pt, dim_t d, Scalar v) noexcept { (d == 0 ? pt.x : pt.y) = v; }
    static constexpr Scalar GetBoxMinC(Box const& b, dim_t d) noexcept { return GetPointC(b.Min, d); }
    static constexpr Scalar GetBoxMaxC(Box const& b, dim_t d) noexcept { return GetPointC(b.Max, d); }
    static constexpr void SetBoxMinC(Box& b, dim_t d, Scalar v) noexcept { SetPointC(b.Min, d, v); }
    static constexpr void SetBoxMaxC(Box& b, dim_t d, Scalar v) noexcept { SetPointC(b.Max, d, v); }
    static constexpr Vector const& GetRayOrigin(Ray const& r) noexcept { return r.Origin; }
    static constexpr Vector const& GetRayDirection(Ray const& r) noexcept { return r.Direction; }
    static constexpr Vector const& GetPlaneNormal(Plane const& p) noexcept { return p.Normal; }
    static constexpr Scalar GetPlaneOrigoDistance(Plane const& p) noexcept { return p.OrigoDistance; }
  };

  TEST(DynamicHashCoreRegressionTests, BatchUpdate_NonDefaultConstructibleGeometry)
  {
    using RigidPoint2D = BatchUpdateRigidPoint2D;
    using RigidBox2D = BatchUpdateRigidBox2D;
    using RigidTree = OrthoTreeBase<
      PointEntitySpanAdapter<RigidPoint2D>,
      GeneralGeometryAdapter<BatchUpdateRigidBaseGA>,
      PointConfiguration<NodeGeometryStorage::MBR, true>>;

    std::vector<RigidPoint2D> pts = {
      RigidPoint2D(1.0, 1.0),
      RigidPoint2D(8.0, 8.0),
      RigidPoint2D(2.0, 7.0),
    };
    RigidBox2D const domain(RigidPoint2D(0.0, 0.0), RigidPoint2D(10.0, 10.0));
    RigidTree tree(pts, 4, domain, 1);

    std::vector<std::pair<index_t, RigidPoint2D>> updates = {
      { 0, RigidPoint2D(9.0, 2.0) },
      { 2, RigidPoint2D(3.0, 3.0) },
    };
    EXPECT_TRUE(tree.Update(updates, pts));
    pts[0] = updates[0].second;
    pts[2] = updates[1].second;

    EXPECT_EQ((std::vector<index_t>{ 0 }), tree.PickSearch(RigidPoint2D(9.0, 2.0), pts, 1e-6));
    EXPECT_EQ((std::vector<index_t>{ 2 }), tree.PickSearch(RigidPoint2D(3.0, 3.0), pts, 1e-6));
  }

  TEST(DynamicHashCoreRegressionTests, BatchUpdate_AllSourceNodeCompactionPaths)
  {
    // Exercise all 4 compaction branches in ExecuteBatchUpdate in a single batch:
    //  - Leaf A (coincident at maxDepth, 50 pts): remove 15 (remCount > 8 && segSize > 32 -> unordered_set path)
    //  - Leaf B (coincident at maxDepth, 10 pts): remove 3  (1 < remCount <= 8 -> linear scan path)
    //  - Leaf C (2 pts):                          remove 1  (remCount == 1 -> RemoveNodeEntity path)
    //  - Leaf D (2 pts):                          remove 2  (remCount >= segSize -> ClearNodeEntities + prune path)
    auto const domain = BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 16.0, 16.0, 16.0 } };
    std::vector<Point3D> pts;
    pts.reserve(64);
    for (int i = 0; i < 50; ++i)
      pts.push_back({ 0.5, 0.5, 0.5 }); // Leaf A [0..49]
    for (int i = 0; i < 10; ++i)
      pts.push_back({ 15.5, 0.5, 0.5 }); // Leaf B [50..59]
    pts.push_back({ 0.5, 15.5, 0.5 });   // Leaf C [60..61]
    pts.push_back({ 0.5, 15.5, 0.5 });
    pts.push_back({ 15.5, 15.5, 15.5 }); // Leaf D [62..63]
    pts.push_back({ 15.5, 15.5, 15.5 });

    OctreePoint tree(pts, 3, domain, 4);
    auto const leafDNodeBefore = tree.Find(index_t(62));

    auto const destPt = Point3D{ 4.5, 4.5, 12.5 }; // empty octant [0,8]x[0,8]x[8,16]
    std::vector<std::pair<index_t, Point3D>> updates;
    for (index_t i = 0; i < 15; ++i)
      updates.emplace_back(i, destPt); // 15 from Leaf A
    for (index_t i = 50; i < 53; ++i)
      updates.emplace_back(i, destPt); // 3 from Leaf B
    updates.emplace_back(index_t(60), destPt); // 1 from Leaf C
    updates.emplace_back(index_t(62), destPt); // 2 from Leaf D (all)
    updates.emplace_back(index_t(63), destPt);

    EXPECT_TRUE(tree.Update(updates, pts));
    for (auto const& [id, p] : updates)
      pts[id] = p;

    EXPECT_EQ(size_t(64), tree.GetEntitiesBreadthFirst().size());
    EXPECT_FALSE(tree.HasNode(leafDNodeBefore)); // Leaf D was pruned
    EXPECT_EQ(size_t(35), tree.PickSearch(Point3D{ 0.5, 0.5, 0.5 }, pts, 1e-6).size());
    EXPECT_EQ(size_t(7), tree.PickSearch(Point3D{ 15.5, 0.5, 0.5 }, pts, 1e-6).size());
    EXPECT_EQ((std::vector<index_t>{ 61 }), tree.PickSearch(Point3D{ 0.5, 15.5, 0.5 }, pts, 1e-6));
    EXPECT_EQ(size_t(21), tree.PickSearch(destPt, pts, 1e-6).size());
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

  TEST(ManagedRegressionTests, BatchUpdate_ContiguousIndexed_SparseFullSpanAndBoxMBR)
  {
    auto const domain = BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } };

    // Points: sparse pairs + duplicates + missing ID + oversized full contiguous span
    {
      std::vector<Point3D> pts = {
        { 1.0, 1.0, 1.0 },
        { 2.0, 2.0, 2.0 },
        { 8.0, 8.0, 8.0 },
      };
      OctreePointM managed(pts, 4, domain, 1);

      std::vector<std::pair<index_t, Point3D>> sparse = {
        {  0, { 7.0, 7.0, 7.0 } },
        {  0, { 9.0, 9.0, 9.0 } }, // last-write-wins
        { 10, { 5.0, 5.0, 5.0 } }, // missing
      };
      auto const sparseRes = managed.Update(sparse, SEQ_EXEC);
      EXPECT_FALSE(sparseRes);
      EXPECT_EQ(size_t(1), sparseRes.failedEntities.size());
      EXPECT_TRUE(sparseRes.failedEntities.contains(10));
      EXPECT_DOUBLE_EQ(9.0, managed.Get(0)[0]);
      EXPECT_EQ((std::vector<EntityID>{ 0 }), managed.PickSearch(Point3D{ 9.0, 9.0, 9.0 }, 1e-6));

      // Full contiguous span longer than m_entities: indices 0..2 succeed, index 3 fails
      std::vector<Point3D> oversized = {
        { 3.0, 3.0, 3.0 },
        { 4.0, 4.0, 4.0 },
        { 5.0, 5.0, 5.0 },
        { 6.0, 6.0, 6.0 },
      };
      auto const spanRes = managed.Update(std::span<Point3D const>(oversized), PAR_EXEC);
      EXPECT_FALSE(spanRes);
      EXPECT_EQ(size_t(1), spanRes.failedEntities.size());
      EXPECT_TRUE(spanRes.failedEntities.contains(3));
      EXPECT_EQ(size_t(3), managed.GetData().size());
      EXPECT_DOUBLE_EQ(3.0, managed.Get(0)[0]);
      EXPECT_DOUBLE_EQ(4.0, managed.Get(1)[0]);
      EXPECT_DOUBLE_EQ(5.0, managed.Get(2)[0]);
      EXPECT_EQ((std::vector<EntityID>{ 1 }), managed.PickSearch(Point3D{ 4.0, 4.0, 4.0 }, 1e-6));
    }

    // Boxes: verify MBR tightening through Managed::Update
    {
      std::vector<BoundingBox3D> boxes = {
        { { 0.5, 0.5, 0.5 }, { 1.5, 1.5, 1.5 } },
        { { 8.5, 8.5, 8.5 }, { 9.5, 9.5, 9.5 } },
      };
      OctreeBoxM managed(boxes, 4, domain, 1);

      std::vector<std::pair<index_t, BoundingBox3D>> updates = {
        { 1, { { 2.0, 2.0, 2.0 }, { 3.0, 3.0, 3.0 } } },
      };
      EXPECT_TRUE(managed.Update(updates));

      auto const rootMbr = managed.GetCore().GetNodeBox(managed.GetCore().GetRootNodeValue());
      for (dim_t d = 0; d < 3; ++d)
      {
        EXPECT_NEAR(0.5, rootMbr.Min[d], 1e-9);
        EXPECT_NEAR(3.0, rootMbr.Max[d], 1e-9);
      }
      EXPECT_TRUE(managed.RangeSearch(BoundingBox3D{ { 8.0, 8.0, 8.0 }, { 10.0, 10.0, 10.0 } }, RangeSearchMode::Overlap).empty());
      EXPECT_EQ((std::vector<EntityID>{ 1 }), managed.RangeSearch(BoundingBox3D{ { 1.9, 1.9, 1.9 }, { 3.1, 3.1, 3.1 } }));
    }
  }

  TEST(ManagedRegressionTests, BatchUpdate_EntityKeyed_BestEffortAndLastWriteWins)
  {
    using KeyedPointCore = OrthoTreeBase<PointEntityMapAdapter<Point3D>, GeneralGeometryAdapterND<3, BaseGeometryType>, StrictPointConfig>;
    using KeyedPointM = OrthoTreeManaged<KeyedPointCore>;

    std::unordered_map<index_t, Point3D> initPts = {
      { 1, { 1.0, 1.0, 1.0 } },
      { 2, { 2.0, 2.0, 2.0 } },
      { 3, { 3.0, 3.0, 3.0 } },
      { 4, { 4.0, 4.0, 4.0 } },
    };
    KeyedPointM managed(std::move(initPts), 4, BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } }, 2);

    std::vector<std::pair<index_t, Point3D>> batch = {
      {   1,  { 7.0, 7.0, 7.0 } }, // valid
      {   2,  { 8.0, 8.0, 8.0 } }, // valid then OoS -> fails, keeps 2.0
      {   2, { 50.0, 1.0, 1.0 } },
      {   3, { 99.0, 1.0, 1.0 } }, // OoS then valid -> succeeds, commits 6.5
      {   3,  { 6.5, 6.5, 6.5 } },
      { 999,  { 5.0, 5.0, 5.0 } }, // missing
    };

    auto const res = managed.Update(batch, SEQ_EXEC);
    EXPECT_FALSE(res);
    EXPECT_EQ(size_t(2), res.failedEntities.size());
    EXPECT_TRUE(res.failedEntities.contains(2));
    EXPECT_TRUE(res.failedEntities.contains(999));

    EXPECT_DOUBLE_EQ(7.0, managed.Get(1).second[0]);
    EXPECT_DOUBLE_EQ(2.0, managed.Get(2).second[0]);
    EXPECT_DOUBLE_EQ(6.5, managed.Get(3).second[0]);
    EXPECT_DOUBLE_EQ(4.0, managed.Get(4).second[0]);

    EXPECT_EQ((std::vector<EntityID>{ 1 }), managed.PickSearch(Point3D{ 7.0, 7.0, 7.0 }, 1e-6));
    EXPECT_EQ((std::vector<EntityID>{ 2 }), managed.PickSearch(Point3D{ 2.0, 2.0, 2.0 }, 1e-6));
    EXPECT_EQ((std::vector<EntityID>{ 3 }), managed.PickSearch(Point3D{ 6.5, 6.5, 6.5 }, 1e-6));

    // Also test rvalue std::unordered_map and non-sized views::filter range
    std::unordered_map<index_t, Point3D> mapBatch = {
      { 4, { 9.0, 1.0, 1.0 } },
    };
    EXPECT_TRUE(managed.Update(std::move(mapBatch)));
    EXPECT_DOUBLE_EQ(9.0, managed.Get(4).second[0]);

    std::vector<std::pair<index_t, Point3D>> filterSrc = {
      { 1, { 1.5, 1.5, 1.5 } },
      { 2, { 2.5, 2.5, 2.5 } },
    };
    auto filtered = filterSrc | std::views::filter([](auto const& p) { return p.first == 1; });
    EXPECT_TRUE(managed.Update(filtered));
    EXPECT_DOUBLE_EQ(1.5, managed.Get(1).second[0]);
    EXPECT_DOUBLE_EQ(2.0, managed.Get(2).second[0]);
  }

  struct ManagedStableAdapter : public PointEntitySpanAdapter<Point3D>
  {
    static constexpr EntityIdStrategy ENTITY_ID_STRATEGY = EntityIdStrategy::StableIndex;
    static constexpr void Erase(EntityContainer&, EntityID) noexcept {}
  };

  TEST(ManagedRegressionTests, BatchUpdate_StableIndex_ErasedHole)
  {
    using StableCore =
      OrthoTreeBase<ManagedStableAdapter, GeneralGeometryAdapterND<3, BaseGeometryType>, PointConfiguration<NodeGeometryStorage::MinPoint, true>>;
    using StableManaged = OrthoTreeManaged<StableCore>;

    std::vector<Point3D> pts = {
      { 1.0, 1.0, 1.0 },
      { 2.0, 2.0, 2.0 },
      { 8.0, 8.0, 8.0 },
    };
    StableManaged managed(pts, 4, BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } }, 1);
    ASSERT_TRUE(managed.Erase(index_t(1)));

    std::vector<std::pair<index_t, Point3D>> batch = {
      { 0, { 7.5, 7.5, 7.5 } },
      { 1, { 5.0, 5.0, 5.0 } }, // erased hole -> fails
      { 2, { 1.5, 1.5, 1.5 } },
    };
    auto const res = managed.Update(batch, SEQ_EXEC);
    EXPECT_FALSE(res);
    EXPECT_EQ(size_t(1), res.failedEntities.size());
    EXPECT_TRUE(res.failedEntities.contains(1));

    EXPECT_DOUBLE_EQ(7.5, managed.Get(0)[0]);
    EXPECT_DOUBLE_EQ(2.0, managed.Get(1)[0]); // untouched
    EXPECT_DOUBLE_EQ(1.5, managed.Get(2)[0]);
    EXPECT_EQ((std::vector<EntityID>{ 0 }), managed.PickSearch(Point3D{ 7.5, 7.5, 7.5 }, 1e-6));
    EXPECT_EQ((std::vector<EntityID>{ 2 }), managed.PickSearch(Point3D{ 1.5, 1.5, 1.5 }, 1e-6));
  }
} // namespace ManagedRegressionTests
