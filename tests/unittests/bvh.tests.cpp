#include "pch.h"

#define ORTHOTREE__PUBLIC_NODE_INTERFACE
#include "../include/orthotree/bvh.h"

#include <random>
#include <set>
#include <vector>

using namespace OrthoTree;


namespace BVHTests
{
  namespace StaticBVHLinearCoreTests

  {
    static constexpr std::size_t MAX_ELEMENT_NUM = 2;

    template<typename TCore>
    static std::vector<index_t> CollectAllEntities(TCore const& bvh)
    {
      auto result = std::vector<index_t>{};
      bvh.TraverseNodesDepthFirst([&](auto const nodeValue) {
        for (index_t eid : bvh.GetNodeEntities(nodeValue))
          result.push_back(eid);
        return TraverseControl::Continue;
      });
      return result;
    }

  // public:
    TEST(StaticBVHLinearCoreTests, Test_Create_Empty)
    {
      StaticBVHBox3D bvh;
      auto ok = bvh.Create(std::vector<BoundingBox3D>{}, MAX_ELEMENT_NUM);
      EXPECT_TRUE((ok));
      EXPECT_TRUE((bvh.GetNodeCount() == 0));
    }

    TEST(StaticBVHLinearCoreTests, Test_Create_SingleEntity)
    {
      auto boxes = std::vector<BoundingBox3D>{
        { { 1.0, 2.0, 3.0 }, { 4.0, 5.0, 6.0 } }
      };
      StaticBVHBox3D bvh;
      bvh.Create(boxes, MAX_ELEMENT_NUM);
      EXPECT_TRUE((bvh.GetNodeCount() == 1));
      EXPECT_TRUE((bvh.GetNodeEntityCount(bvh.GetRootNodeValue()) == 1));
    }

    TEST(StaticBVHLinearCoreTests, Test_Create_AllEntitiesPresent)
    {
      auto boxes = std::vector<BoundingBox3D>{
        { { 0.0, 0.0, 0.0 }, { 1.0, 1.0, 1.0 } },
        { { 2.0, 2.0, 2.0 }, { 3.0, 3.0, 3.0 } },
        { { 4.0, 4.0, 4.0 }, { 5.0, 5.0, 5.0 } },
        { { 6.0, 6.0, 6.0 }, { 7.0, 7.0, 7.0 } },
        { { 1.0, 1.0, 1.0 }, { 2.0, 2.0, 2.0 } },
        { { 3.0, 3.0, 3.0 }, { 4.0, 4.0, 4.0 } },
        { { 5.0, 5.0, 5.0 }, { 6.0, 6.0, 6.0 } },
      };
      auto const N = boxes.size();
      StaticBVHBox3D bvh;
      bvh.Create(boxes, MAX_ELEMENT_NUM);
      EXPECT_TRUE((bvh.GetNodeCount() > 0));

      auto ids = CollectAllEntities(bvh);
      EXPECT_TRUE((ids.size() == N));

      auto idSet = std::set<index_t>(ids.begin(), ids.end());
      for (index_t i = 0; i < N; ++i)
        EXPECT_TRUE((idSet.count(i) > 0));
    }

    TEST(StaticBVHLinearCoreTests, Test_Create_NodeCountReasonable)
    {
      constexpr int N = 100;
      auto boxes = std::vector<BoundingBox3D>(N);
      std::mt19937 rng(42);
      std::uniform_real_distribution<double> dist(0.0, 100.0);
      std::uniform_real_distribution<double> sizeDist(0.1, 2.0);
      for (int i = 0; i < N; ++i)
      {
        double x = dist(rng), y = dist(rng), z = dist(rng), s = sizeDist(rng);
        boxes[i] = {
          {     x,     y,     z },
          { x + s, y + s, z + s }
        };
      }

      StaticBVHBox3D bvh;
      bvh.Create(std::span<BoundingBox3D const>(boxes), MAX_ELEMENT_NUM);
      EXPECT_TRUE((bvh.GetNodeCount() >= 1));
      EXPECT_TRUE((bvh.GetNodeCount() <= std::size_t(N) * 4));
    }

    TEST(StaticBVHLinearCoreTests, Test_Create_Points2D)
    {
      auto points = std::vector<Point2D>{
        {  0.0,  0.0 },
        {  1.0,  1.0 },
        {  2.0,  2.0 },
        {  3.0,  3.0 },
        { 10.0, 10.0 },
        { 11.0, 11.0 },
        { 12.0, 12.0 },
      };
      StaticBVHPoint2D bvh;
      bvh.Create(std::span<Point2D const>(points), MAX_ELEMENT_NUM);
      EXPECT_TRUE((bvh.GetNodeCount() >= 1));

      auto ids = CollectAllEntities(bvh);
      EXPECT_TRUE((ids.size() == points.size()));
    }

    TEST(StaticBVHLinearCoreTests, Test_Create_1D)
    {
      auto boxes = std::vector<BoundingBox1D>{
        {  { 0.0 },  { 1.0 } },
        {  { 2.0 },  { 3.0 } },
        {  { 4.0 },  { 5.0 } },
        {  { 6.0 },  { 7.0 } },
        {  { 8.0 },  { 9.0 } },
        { { 10.0 }, { 11.0 } },
        { { 12.0 }, { 13.0 } },
        { { 14.0 }, { 15.0 } },
      };
      StaticBVHBox1D bvh;
      bvh.Create(boxes, 2);
      EXPECT_TRUE((bvh.GetNodeCount() >= 1));

      auto ids = CollectAllEntities(bvh);
      EXPECT_TRUE((ids.size() == boxes.size()));
    }

    TEST(StaticBVHLinearCoreTests, Test_Create_4D)
    {
      constexpr int N = 50;
      auto boxes = std::vector<BoundingBoxND<4>>(N);
      std::mt19937 rng(123);
      std::uniform_real_distribution<double> dist(0.0, 50.0);
      std::uniform_real_distribution<double> sizeDist(0.1, 1.0);
      for (int i = 0; i < N; ++i)
        for (int d = 0; d < 4; ++d)
        {
          double v = dist(rng), s = sizeDist(rng);
          boxes[i].Min[d] = v;
          boxes[i].Max[d] = v + s;
        }

      StaticBVHBox4D bvh;
      bvh.Create(std::span<BoundingBoxND<4> const>(boxes), MAX_ELEMENT_NUM);
      EXPECT_TRUE((bvh.GetNodeCount() >= 1));

      auto ids = CollectAllEntities(bvh);
      EXPECT_TRUE((ids.size() == std::size_t(N)));
    }

    TEST(StaticBVHLinearCoreTests, Test_Create_CustomChildNum)
    {
      auto boxes = std::vector<BoundingBox3D>();
      for (int i = 0; i < 64; ++i)
      {
        double x = static_cast<double>(i % 4) * 10.0;
        double y = static_cast<double>((i / 4) % 4) * 10.0;
        double z = static_cast<double>(i / 16) * 10.0;
        boxes.push_back(
          {
            {       x,       y,       z },
            { x + 1.0, y + 1.0, z + 1.0 }
        });
      }

      StaticBVHNBoxND<3, 4> bvh4;
      bvh4.Create(boxes, MAX_ELEMENT_NUM);
      StaticBVHNBoxND<3, 16> bvh16;
      bvh16.Create(boxes, MAX_ELEMENT_NUM);
      EXPECT_TRUE((bvh4.GetNodeCount() >= 1));
      EXPECT_TRUE((bvh16.GetNodeCount() >= 1));
    }

    TEST(StaticBVHLinearCoreTests, Test_Create_DuplicateEntities)
    {
      auto boxes = std::vector<BoundingBox3D>{
        { { 1.0, 1.0, 1.0 }, { 2.0, 2.0, 2.0 } },
        { { 1.0, 1.0, 1.0 }, { 2.0, 2.0, 2.0 } },
        { { 1.0, 1.0, 1.0 }, { 2.0, 2.0, 2.0 } },
        { { 1.0, 1.0, 1.0 }, { 2.0, 2.0, 2.0 } },
      };
      StaticBVHBox3D bvh;
      bvh.Create(std::span<BoundingBox3D const>(boxes), MAX_ELEMENT_NUM);
      EXPECT_TRUE((bvh.GetNodeCount() >= 1));

      auto ids = CollectAllEntities(bvh);
      EXPECT_TRUE((ids.size() == 4));
    }

    TEST(StaticBVHLinearCoreTests, Test_Create_LargeDataset)
    {
      constexpr int N = 10000;
      auto boxes = std::vector<BoundingBox3D>(N);
      std::mt19937 rng(999);
      std::uniform_real_distribution<double> dist(0.0, 1000.0);
      std::uniform_real_distribution<double> sizeDist(0.01, 5.0);
      for (int i = 0; i < N; ++i)
      {
        double x = dist(rng), y = dist(rng), z = dist(rng), s = sizeDist(rng);
        boxes[i] = {
          {     x,     y,     z },
          { x + s, y + s, z + s }
        };
      }

      StaticBVHBox3D bvh;
      bvh.Create(std::span<BoundingBox3D const>(boxes), MAX_ELEMENT_NUM);
      EXPECT_TRUE((bvh.GetNodeCount() >= 1));

      auto ids = CollectAllEntities(bvh);
      EXPECT_TRUE((ids.size() == std::size_t(N)));
    }

    TEST(StaticBVHLinearCoreTests, Test_Create_FewEntities)
    {
      auto boxes = std::vector<BoundingBox3D>{
        { { 0.0, 0.0, 0.0 }, { 1.0, 1.0, 1.0 } },
        { { 2.0, 2.0, 2.0 }, { 3.0, 3.0, 3.0 } },
        { { 4.0, 4.0, 4.0 }, { 5.0, 5.0, 5.0 } },
      };
      StaticBVHBox3D bvh;
      bvh.Create(std::span<BoundingBox3D const>(boxes), 3);
      EXPECT_TRUE((bvh.GetNodeCount() == 1));
      EXPECT_TRUE((bvh.GetNodeEntityCount(bvh.GetRootNodeValue()) == 3));
    }

    TEST(StaticBVHLinearCoreTests, Test_Create_SmallMaxElements)
    {
      auto boxes = std::vector<BoundingBox3D>{
        { { 0.0, 0.0, 0.0 }, { 1.0, 1.0, 1.0 } },
        { { 2.0, 2.0, 2.0 }, { 3.0, 3.0, 3.0 } },
        { { 4.0, 4.0, 4.0 }, { 5.0, 5.0, 5.0 } },
        { { 6.0, 6.0, 6.0 }, { 7.0, 7.0, 7.0 } },
        { { 8.0, 8.0, 8.0 }, { 9.0, 9.0, 9.0 } },
      };
      StaticBVHBox3D bvh;
      bvh.Create(std::span<BoundingBox3D const>(boxes), 1);
      EXPECT_TRUE((bvh.GetNodeCount() > 1));

      auto ids = CollectAllEntities(bvh);
      EXPECT_TRUE((ids.size() == 5));
    }

    TEST(StaticBVHLinearCoreTests, Test_Create_2DBoxes)
    {
      auto boxes = std::vector<BoundingBox2D>{
        { { 0.0, 0.0 }, { 1.0, 1.0 } },
        { { 1.0, 1.0 }, { 2.0, 2.0 } },
        { { 2.0, 2.0 }, { 3.0, 3.0 } },
        { { 3.0, 3.0 }, { 4.0, 4.0 } },
        { { 1.2, 1.2 }, { 2.8, 2.8 } },
      };
      StaticBVHBox2D bvh;
      bvh.Create(boxes, MAX_ELEMENT_NUM);
      EXPECT_TRUE((bvh.GetNodeCount() >= 1));
    }

    TEST(StaticBVHLinearCoreTests, Test_Create_EntitiesOnLine)
    {
      auto boxes = std::vector<BoundingBox3D>();
      for (int i = 0; i < 100; ++i)
      {
        double x = static_cast<double>(i);
        boxes.push_back(
          {
            {       x, 0.0, 0.0 },
            { x + 0.5, 0.5, 0.5 }
        });
      }
      StaticBVHBox3D bvh;
      bvh.Create(boxes, 4);
      EXPECT_TRUE((bvh.GetNodeCount() >= 1));

      auto ids = CollectAllEntities(bvh);
      EXPECT_TRUE((ids.size() == 100));
    }

    TEST(StaticBVHLinearCoreTests, Test_Create_Clustered)
    {
      auto boxes = std::vector<BoundingBox3D>();
      for (int i = 0; i < 20; ++i)
      {
        double v = static_cast<double>(i) * 0.1;
        boxes.push_back(
          {
            {        v,        v,        v },
            { v + 0.05, v + 0.05, v + 0.05 }
        });
      }
      for (int i = 0; i < 20; ++i)
      {
        double v = 100.0 + static_cast<double>(i) * 0.1;
        boxes.push_back(
          {
            {        v,        v,        v },
            { v + 0.05, v + 0.05, v + 0.05 }
        });
      }

      StaticBVHBox3D bvh;
      bvh.Create(boxes, 4);
      EXPECT_TRUE((bvh.GetNodeCount() >= 1));

      auto ids = CollectAllEntities(bvh);
      EXPECT_TRUE((ids.size() == 40));
    }

    TEST(StaticBVHLinearCoreTests, Test_ChildrenInRange)
    {
      constexpr int N = 200;
      auto boxes = std::vector<BoundingBox3D>(N);
      std::mt19937 rng(7777);
      std::uniform_real_distribution<double> dist(0.0, 100.0);
      std::uniform_real_distribution<double> sizeDist(0.1, 2.0);
      for (int i = 0; i < N; ++i)
      {
        double x = dist(rng), y = dist(rng), z = dist(rng), s = sizeDist(rng);
        boxes[i] = {
          {     x,     y,     z },
          { x + s, y + s, z + s }
        };
      }

      StaticBVHBox3D bvh;
      bvh.Create(std::span<BoundingBox3D const>(boxes), 4);
      auto const nodeCount = bvh.GetNodeCount();

      bvh.TraverseNodesDepthFirst([&](auto const nodeValue) {
        for (auto const childID : bvh.GetNodeChildren(nodeValue))
          EXPECT_TRUE((static_cast<std::size_t>(childID) < nodeCount));
        return TraverseControl::Continue;
      });
    }

    TEST(StaticBVHLinearCoreTests, Test_TwoFarApart)
    {
      auto boxes = std::vector<BoundingBox3D>{
        {       { 0.0, 0.0, 0.0 },       { 1.0, 1.0, 1.0 } },
        { { 100.0, 100.0, 100.0 }, { 101.0, 101.0, 101.0 } },
      };
      StaticBVHBox3D bvh;
      bvh.Create(boxes, MAX_ELEMENT_NUM);
      EXPECT_TRUE((bvh.GetNodeCount() >= 1));

      auto ids = CollectAllEntities(bvh);
      EXPECT_TRUE((ids.size() == 2));
    }

    TEST(StaticBVHLinearCoreTests, EmptyAndDefaultConstructed_SafeAccess)
    {
      StaticBVHPoint3D bvh;
      EXPECT_EQ(size_t(0), bvh.GetNodeCount());
      EXPECT_EQ(depth_t(0), bvh.GetDepthNo());
      EXPECT_EQ(INVALID_DEPTH, bvh.GetMaxDepthID());

      auto const box = bvh.GetBox();
      EXPECT_DOUBLE_EQ(0.0, box.Min[0]);
      EXPECT_DOUBLE_EQ(0.0, box.Max[0]);

      auto const children = bvh.GetNodeChildren(0);
      EXPECT_EQ(children.begin(), children.end());
    }

    TEST(StaticBVHLinearCoreTests, ReCreate_ClearsPreviousStateAndHandlesEmpty)
    {
      std::vector<Point3D> points20;
      for (int i = 0; i < 20; ++i)
        points20.push_back({ double(i), double(i * 2), double(i * 3) });

      StaticBVHPoint3D bvh;
      EXPECT_TRUE(bvh.Create(points20, 2));
      EXPECT_EQ(size_t(20), CollectAllEntities(bvh).size());

      std::vector<Point3D> points3 = {
        { 0.0, 0.0, 0.0 },
        { 1.0, 0.0, 0.0 },
        { 2.0, 0.0, 0.0 },
      };
      EXPECT_TRUE(bvh.Create(points3, 2));
      EXPECT_EQ(size_t(3), CollectAllEntities(bvh).size());

      EXPECT_TRUE(bvh.Create(std::vector<Point3D>{}, 2));
      EXPECT_EQ(size_t(0), bvh.GetNodeCount());
      EXPECT_EQ(depth_t(0), bvh.GetDepthNo());
      EXPECT_EQ(INVALID_DEPTH, bvh.GetMaxDepthID());
    }

    TEST(StaticBVHLinearCoreTests, StoragePromotion_AvoidsNodeStorage256Overflow)
    {
      constexpr std::size_t N = 150;
      std::vector<BoundingBox3D> boxes;
      boxes.reserve(N);
      for (std::size_t i = 0; i < N; ++i)
      {
        double const x = static_cast<double>(i * 3);
        boxes.push_back({ { x, 0.0, 0.0 }, { x + 1.0, 1.0, 1.0 } });
      }

      StaticBVHBox3D bvh;
      EXPECT_TRUE(bvh.Create(boxes, 1));
      EXPECT_GT(bvh.GetNodeCount(), N);
      EXPECT_EQ(N, CollectAllEntities(bvh).size());

      auto const found = bvh.RangeSearch(BoundingBox3D{ { -1.0, -1.0, -1.0 }, { 500.0, 2.0, 2.0 } }, boxes);
      EXPECT_EQ(N, found.size());
    }

    TEST(StaticBVHLinearCoreTests, FindBestSplitAxis_CoincidentAndExtremeValues)
    {
      std::vector<Point3D> points = {
        {   1.0,   1.0, 1.0 },
        {   1.0,   1.0, 1.0 },
        { -1e100, 0.0, 0.0 },
        {  1e100, 0.0, 0.0 },
        { std::numeric_limits<double>::quiet_NaN(), 0.0, 0.0 },
      };

      StaticBVHPoint3D bvh;
      EXPECT_TRUE(bvh.Create(points, 1));
      EXPECT_EQ(points.size(), CollectAllEntities(bvh).size());
    }

#ifdef GTEST_HAS_DEATH_TEST
    TEST(StaticBVHLinearCoreTests, Create_ZeroMaxElementNo_Crashes)
    {
      std::vector<Point3D> points = {
        { 0.0, 0.0, 0.0 },
        { 1.0, 1.0, 1.0 },
      };
      StaticBVHPoint3D bvh;
      EXPECT_DEATH({ bvh.Create(points, 0); }, "");
    }
#endif
  }


  namespace ManagedBVHTests

  {
  // public:
    TEST(ManagedBVHTests, Test_ManagedBVH_Point3DM_Create)
    {
      auto points = std::vector<Point3D>{
        { 0.0, 0.0, 0.0 },
        { 1.0, 1.0, 1.0 },
        { 2.0, 2.0, 2.0 },
        { 3.0, 3.0, 3.0 }
      };

      StaticBVHPoint3DM bvh(points, 2);
      EXPECT_EQ(points.size(), bvh.GetData().size());
      EXPECT_TRUE((bvh.GetCore().GetNodeCount() > 0));
    }

    TEST(ManagedBVHTests, Test_ManagedBVH_Box3DM_RangeSearch)
    {
      auto boxes = std::vector<BoundingBox3D>{
        { { 0.0, 0.0, 0.0 }, { 1.0, 1.0, 1.0 } },
        { { 2.0, 2.0, 2.0 }, { 3.0, 3.0, 3.0 } },
        { { 4.0, 4.0, 4.0 }, { 5.0, 5.0, 5.0 } }
      };

      StaticBVHBox3DM bvh(boxes, 1);

      auto found = bvh.RangeSearch({ { 0.5, 0.5, 0.5 }, { 2.5, 2.5, 2.5 } }, RangeSearchMode::Overlap);
      EXPECT_EQ(size_t(2), found.size());
    }

    TEST(ManagedBVHTests, Test_ManagedBVH_PointMap3DM)
    {
      auto points = std::unordered_map<index_t, Point3D>{
        { 10, { 0.0, 0.0, 0.0 } },
        { 20, { 1.0, 1.0, 1.0 } },
        { 30, { 5.0, 5.0, 5.0 } }
      };

      StaticBVHPointMap3DM bvh(points, 1);
      EXPECT_EQ(size_t(3), bvh.GetData().size());

      auto found = bvh.RangeSearch({ { -0.5, -0.5, -0.5 }, { 1.5, 1.5, 1.5 } });
      EXPECT_EQ(size_t(2), found.size());

      // Check if IDs are correct (keyed)
      bool found10 = false;
      bool found20 = false;
      for (auto id : found)
      {
        if (id == 10) found10 = true;
        if (id == 20) found20 = true;
      }
      EXPECT_TRUE((found10));
      EXPECT_TRUE((found20));
    }
  }
} // namespace BVHTests
