#include "pch.h"

#include <charconv>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <string_view>

using namespace OrthoTree;
using namespace OrthoTreeTestHelpers;
using std::array;
using std::vector;

namespace Box_SearchTest
{
  TEST(Box_SearchTest, CollistionDetection__0040_3565__P30)
  {
    auto constexpr vBoxL = array{
      BoundingBox1D{ 0.0, 1.0 },
      BoundingBox1D{ 1.0, 2.0 },
      BoundingBox1D{ 2.0, 3.0 },
      BoundingBox1D{ 3.0, 4.0 }
    };
    auto const treeL = DualtreeBox(vBoxL, 3, std::nullopt, 1);

    auto constexpr vBoxR = array{
      BoundingBox1D{ 3.5, 4.5 },
      BoundingBox1D{ 4.5, 5.5 },
      BoundingBox1D{ 5.5, 6.5 }
    };
    auto const treeR = DualtreeBox(vBoxR, 3, std::nullopt, 1);

    auto const ret = DualtreeBox::CollisionDetection(treeL, vBoxL, treeR, vBoxR);

    auto constexpr aExpected = std::pair<index_t, index_t>{ 3, 0 };
    EXPECT_EQ(ret.size(), size_t(1));
    EXPECT_EQ(ret[0].first, aExpected.first);
    EXPECT_EQ(ret[0].second, aExpected.second);
  }

  TEST(Box_SearchTest, CollistionDetection__Complex1)
  {
    auto constexpr vBoxL = array{
      BoundingBox1D{ 0.0, 4.0 },
      BoundingBox1D{ 0.0, 2.0 },
      BoundingBox1D{ 2.0, 4.0 },
      BoundingBox1D{ 0.0, 1.0 },
      BoundingBox1D{ 1.0, 2.0 },
      BoundingBox1D{ 2.0, 3.0 },
      BoundingBox1D{ 3.0, 4.0 }
    };
    auto const treeL = DualtreeBox(vBoxL, 3, std::nullopt, 1);

    auto constexpr vBoxR = array{
      BoundingBox1D{ 2.0, 6.0 },
      BoundingBox1D{ 2.0, 4.0 },
      BoundingBox1D{ 4.0, 6.0 },
      BoundingBox1D{ 2.0, 3.0 },
      BoundingBox1D{ 3.0, 4.0 },
      BoundingBox1D{ 4.0, 5.0 },
      BoundingBox1D{ 5.0, 6.0 }
    };
    auto const treeR = DualtreeBox(vBoxR, 3, std::nullopt, 1);

    auto const vActual = DualtreeBox::CollisionDetection(treeL, vBoxL, treeR, vBoxR);

    using EntityPair = std::pair<EntityID, EntityID>;
    auto constexpr aExpected = std::array{
      EntityPair{ 0, 0 }, // Level 0
      EntityPair{ 0, 1 },
      EntityPair{ 2, 0 }, // Level 1
      EntityPair{ 2, 1 },
      EntityPair{ 0, 3 }, // Level 2
      EntityPair{ 2, 3 },
      EntityPair{ 5, 0 },
      EntityPair{ 5, 1 },
      EntityPair{ 5, 3 }, // ==
      EntityPair{ 0, 4 },
      EntityPair{ 2, 4 },
      EntityPair{ 6, 0 },
      EntityPair{ 6, 1 },
      EntityPair{ 6, 4 }, // ==
    };
    EXPECT_EQ(aExpected.size(), vActual.size());
    EXPECT_TRUE((std::ranges::is_permutation(aExpected, vActual, [](auto const& p1, auto const& p2) { return p1.first == p2.first && p1.second == p2.second; })));
  }

  TEST(Box_SearchTest, CollistionDetection__33_24_34)
  {
    auto constexpr boxesL = array{
      BoundingBox2D{ { 0.0, 0.0 }, { 1.0, 1.0 } },
      BoundingBox2D{ { 1.0, 1.0 }, { 2.0, 2.0 } },
      BoundingBox2D{ { 2.0, 2.0 }, { 3.0, 3.0 } },
      BoundingBox2D{ { 3.0, 3.0 }, { 4.0, 4.0 } },
    };

    auto constexpr boxesR = array{
      BoundingBox2D{ { 2.0, 0.0 }, { 3.0, 1.0 } },
      BoundingBox2D{ { 3.0, 1.0 }, { 4.0, 2.0 } },
      BoundingBox2D{ { 3.0, 2.0 }, { 4.0, 3.0 } },
      BoundingBox2D{ { 2.0, 3.0 }, { 4.0, 4.0 } },
      BoundingBox2D{ { 2.5, 2.5 }, { 3.5, 3.5 } },
    };

    auto const qtL = QuadtreeBox(boxesL, 3, std::nullopt, 2);
    auto const qtR = QuadtreeBox(boxesR, 3, std::nullopt, 2);

    auto const aActualPair = QuadtreeBox::CollisionDetection(qtL, boxesL, qtR, boxesR); // { {3, 3}, {2, 4}, {3, 4} }

    auto constexpr aExpectedPair = array{
      std::pair<EntityID, EntityID>{ 3, 3 }, // Level 0
      std::pair<EntityID, EntityID>{ 2, 4 },
      std::pair<EntityID, EntityID>{ 3, 4 }, // Level 1
    };
    EXPECT_EQ(aExpectedPair.size(), aActualPair.size());
    EXPECT_TRUE((std::ranges::is_permutation(aExpectedPair, aActualPair, [](auto const& p1, auto const& p2) {
      return p1.first == p2.first && p1.second == p2.second;
    })));
  }
} // namespace Box_SearchTest

namespace LongIntTest
{
  template<dim_t nDim, typename TScalar>
  static vector<BoundingBoxND<nDim, TScalar>> readBoxCloud(std::filesystem::path const& path)
  {
    auto boxes = vector<BoundingBoxND<nDim, TScalar>>{};
    auto file = std::ifstream(path, std::ios::in);
    if (file.fail())
      return boxes;

    auto line = std::string{};
    while (std::getline(file, line))
    {
      if (file.fail())
        return boxes;

      auto& box = boxes.emplace_back();
      auto sw = std::string_view(line).substr(22);
      for (int iDim = 0; iDim < nDim; ++iDim)
      {
        auto const [ptr, ec] = std::from_chars(sw.data(), sw.data() + sw.length(), box.Min[iDim]);
        if (ec != std::errc{})
          return boxes;

        sw.remove_prefix(ptr - sw.data());
        if (!sw.empty())
          sw.remove_prefix(2);
      }

      sw.remove_prefix(9);
      for (int iDim = 0; iDim < nDim; ++iDim)
      {
        auto const [ptr, ec] = std::from_chars(sw.data(), sw.data() + sw.length(), box.Max[iDim]);
        if (ec != std::errc{})
          return boxes;

        sw.remove_prefix(ptr - sw.data());
        if (!sw.empty())
          sw.remove_prefix(2);
      }
    }

    return boxes;
  }

  template<int nDim, typename TScalar>
  static vector<PointND<nDim, TScalar>> readPointCloud(std::filesystem::path const& path)
  {
    auto points = vector<PointND<nDim, TScalar>>{};
    auto file = std::ifstream(path, std::ios::in);
    if (file.fail())
      return points;

    auto line = std::string{};
    while (std::getline(file, line))
    {
      if (file.fail())
        return points;

      auto& point = points.emplace_back();
      auto sw = std::string_view(line).substr(18);
      for (int iDim = 0; iDim < nDim; ++iDim)
      {
        auto const [ptr, ec] = std::from_chars(sw.data(), sw.data() + sw.length(), point[iDim]);
        if (ec != std::errc{})
          return points;

        sw.remove_prefix(ptr - sw.data());
        if (iDim < nDim - 1)
          sw.remove_prefix(3);
      }
    }

    return points;
  }

  template<int nDim, typename TScalar>
  [[maybe_unused]] static std::vector<PointND<nDim, TScalar>> readPointCloud__DXF_CSV(std::filesystem::path const& path)
  {
    auto points = std::vector<PointND<nDim, TScalar>>{};
    auto file = std::ifstream(path, std::ios::in);
    if (file.fail())
      return points;

    auto line = std::string{};
    while (std::getline(file, line))
    {
      if (file.fail())
        return points;

      if (line.find("AcDbEntity:AcDbPoint") == std::string::npos)
        continue;

      auto& point = points.emplace_back();
      auto sw = std::string_view(line);
      for (int iDim = 0; iDim < nDim; ++iDim)
      {
        auto const [ptr, ec] = std::from_chars(sw.data(), sw.data() + sw.length(), point[iDim]);
        if (ec != std::errc{})
          return points;

        sw.remove_prefix(ptr - sw.data());
        if (iDim < nDim - 1)
          sw.remove_prefix(1);
      }
    }

    return points;
  }

  TEST(LongIntTest, Issue26)
  {
    const auto boxes = readBoxCloud<3, float>("../../../bbox_output.txt");
    if (boxes.empty())
      return;

    using Tree = OrthoTreeBoxManagedND<3, true, float>;
    auto const tree = Tree(boxes, 4, std::nullopt, 21, false);

    const auto boxOfTree = tree.GetCore().GetBox();
    const float rayIntersectTolerance = 0.1f;

    auto points = readPointCloud<3, float>("../../../pos_input.txt");
    auto searchSizeYs = vector(points.size(), 100.0f);
    if (points.empty())
    {
      srand(0);
      for (int iTry = 0; iTry < 100; ++iTry)
      {
        constexpr int mod = 1000;
        constexpr auto modr = 0.0011f;
        const float searchSizeY = float(rand() % mod) * modr * (boxOfTree.Max[1] - boxOfTree.Min[1]);
        searchSizeYs.emplace_back(searchSizeY);

        const auto x = float(rand() % mod) * modr * (boxOfTree.Max[0] - boxOfTree.Min[0]);
        const auto y = float(rand() % mod) * modr * (boxOfTree.Max[1] - boxOfTree.Min[1]);
        const auto z = float(rand() % mod) * modr * (boxOfTree.Max[2] - boxOfTree.Min[2]);
        points.emplace_back(Tree::TVector{ x, y, z });
      }
    }

    for (std::size_t pointID = 0; pointID < points.size(); ++pointID)
    {
      const auto searchBox = Tree::TBox{
        { points[pointID][0] - rayIntersectTolerance, points[pointID][1] - searchSizeYs[pointID], points[pointID][2] - rayIntersectTolerance },
        { points[pointID][0] + rayIntersectTolerance, points[pointID][1] + rayIntersectTolerance, points[pointID][2] + rayIntersectTolerance }
      };

      auto resultOfBruteForce = vector<EntityID>{};
      auto const boxNo = boxes.size();
      for (EntityID id = 0; id < boxNo; ++id)
      {
        if (Tree::GA::AreBoxesOverlapped(searchBox, boxes[id], false, false))
          resultOfBruteForce.emplace_back(id);
      }

      auto resultOfSearchBox = tree.RangeSearch(searchBox, RangeSearchMode::Overlap);
      std::ranges::sort(resultOfSearchBox);

      std::vector<OctreeBox::NodeID> nodeIDs;
      for (auto entityID : resultOfBruteForce)
        nodeIDs.emplace_back(tree.GetCore().Find(entityID));

      auto resultOfRay = tree.RayIntersectedAll(points[pointID], { 0.0, -1.0, 0.0 }, rayIntersectTolerance, searchSizeYs[pointID]);
      std::ranges::sort(resultOfRay);
      std::vector<OctreeBox::NodeID> nodeIDRs;
      for (auto entityID : resultOfRay)
        nodeIDRs.emplace_back(tree.GetCore().Find(entityID));

      EXPECT_TRUE((resultOfBruteForce == resultOfSearchBox));
      EXPECT_TRUE((resultOfBruteForce == resultOfRay));
    }
  }

  template<dim_t N>
  static vector<std::pair<EntityID, EntityID>> BruteForceCollisionDetection(vector<BoundingBoxND<N>> const& boxes)
  {
    auto collidedEntities = vector<std::pair<EntityID, EntityID>>{};
    auto const nid = EntityID(boxes.size());
    for (EntityID i = 0; i < nid; ++i)
      for (EntityID j = i + 1; j < nid; ++j)
        if (GeneralGeometryAdapterTemplate<N, PointND<N>, BoundingBoxND<N>, RayND<N>, PlaneND<N>>::AreBoxesOverlapped(boxes[i], boxes[j], false))
          collidedEntities.emplace_back(i, j);

    return collidedEntities;
  }

  static bool IsAllElementInsideNodes(auto const& tree, auto const& boxes)
  {
    using GA = typename std::remove_cvref_t<decltype(tree)>::GA;
    bool isOK = true;
    tree.TraverseNodesDepthFirst([&](auto const nodeValue) {
      auto const& entityIDs = tree.GetNodeEntities(nodeValue);
      auto const& nodeBox = tree.GetNodeBox(nodeValue);
      for (auto const entityID : entityIDs)
      {
        if (!GA::AreBoxesOverlapped(nodeBox, boxes[entityID], true))
        {
          isOK = false;
          return TraverseControl::Terminate;
        }
      }
      return TraverseControl::Continue;
    });

    return isOK;
  }

  TEST(LongIntTest, Issue38_ParallelCollisionDetection_Random)
  {
    constexpr dim_t N = 3;
    constexpr bool IS_LOOSE_TREE = true;
    constexpr auto EXEC_MODE = SEQ_EXEC;
    auto execTag = PAR_EXEC;

    constexpr std::size_t boxNo = 1000;

    auto const spaceMax = 8.0;
    auto const sizeMax = 2.0;
    auto rng = std::mt19937(0);
    for (std::size_t c = 0; c < 10; ++c)
    {
      auto boxes = vector<BoundingBoxND<N>>(boxNo);
      boxes[0].Min.fill(0.0);
      boxes[0].Max.fill(sizeMax);
      boxes[1].Min.fill(spaceMax - sizeMax);
      boxes[1].Max.fill(spaceMax);

      for (std::size_t i = 2; i < boxNo; ++i)
      {
        for (dim_t d = 0; d < N; ++d)
        {
          boxes[i].Min[d] = std::min(double(rng() % 10000) / 10000.0 * spaceMax, spaceMax - 0.1);
          boxes[i].Max[d] = std::min(boxes[i].Min[d] + double(rng() % 10000) / 10000.0 * sizeMax, spaceMax);
        }
      }

      auto const tree = OrthoTreeBoxND<N, IS_LOOSE_TREE>(EXEC_MODE, boxes, 10, std::nullopt, 5);
      IsAllElementInsideNodes(tree, boxes);
      auto const expectedResult = BruteForceCollisionDetection(boxes);
      auto actualResult = tree.template CollisionDetection<decltype(execTag)>(boxes);
      for (auto& [a, b] : actualResult)
        if (a > b)
          std::swap(a, b);

      std::ranges::sort(actualResult);
      EXPECT_TRUE((actualResult == expectedResult));
    }
  }
} // namespace LongIntTest

namespace CollisionDetectionTests
{
  template<dim_t N>
  static vector<std::pair<EntityID, EntityID>> BruteForceBoxSelf(vector<BoundingBoxND<N>> const& boxes, double tolerance = GeneralGeometryAdapterND<N>::BASE_TOLERANCE)
  {
    using GA = GeneralGeometryAdapterND<N>;
    vector<std::pair<EntityID, EntityID>> expected;
    auto const n = static_cast<EntityID>(boxes.size());
    for (EntityID i = 0; i < n; ++i)
      for (EntityID j = i + 1; j < n; ++j)
        if (GA::AreBoxesOverlappedStrict(boxes[i], boxes[j], tolerance))
          expected.emplace_back(i, j);
    return expected;
  }

  template<dim_t N>
  static vector<std::pair<EntityID, EntityID>> BruteForceBoxCross(
    vector<BoundingBoxND<N>> const& boxesL,
    vector<BoundingBoxND<N>> const& boxesR,
    double tolerance = GeneralGeometryAdapterND<N>::BASE_TOLERANCE)
  {
    using GA = GeneralGeometryAdapterND<N>;
    vector<std::pair<EntityID, EntityID>> expected;
    auto const nL = static_cast<EntityID>(boxesL.size());
    auto const nR = static_cast<EntityID>(boxesR.size());
    for (EntityID i = 0; i < nL; ++i)
      for (EntityID j = 0; j < nR; ++j)
        if (GA::AreBoxesOverlappedStrict(boxesL[i], boxesR[j], tolerance))
          expected.emplace_back(i, j);
    return expected;
  }

  template<std::size_t N>
  static vector<std::pair<EntityID, EntityID>> BruteForcePointSelf(vector<std::array<BaseGeometryType, N>> const& points, double tolerance)
  {
    using GA = GeneralGeometryAdapterND<static_cast<dim_t>(N)>;
    vector<std::pair<EntityID, EntityID>> expected;
    auto const n = static_cast<EntityID>(points.size());
    for (EntityID i = 0; i < n; ++i)
      for (EntityID j = i + 1; j < n; ++j)
        if (GA::ArePointsEqual(points[i], points[j], tolerance))
          expected.emplace_back(i, j);
    return expected;
  }

  template<std::size_t N>
  static vector<std::pair<EntityID, EntityID>> BruteForcePointCross(
    vector<std::array<BaseGeometryType, N>> const& pointsL, vector<std::array<BaseGeometryType, N>> const& pointsR, double tolerance)
  {
    using GA = GeneralGeometryAdapterND<static_cast<dim_t>(N)>;
    vector<std::pair<EntityID, EntityID>> expected;
    auto const nL = static_cast<EntityID>(pointsL.size());
    auto const nR = static_cast<EntityID>(pointsR.size());
    for (EntityID i = 0; i < nL; ++i)
      for (EntityID j = 0; j < nR; ++j)
        if (GA::ArePointsEqual(pointsL[i], pointsR[j], tolerance))
          expected.emplace_back(i, j);
    return expected;
  }

  static vector<BoundingBox3D> GenerateRandomBoxes3D(std::size_t count, uint32_t seed, double spaceMax = 10.0, double sizeMax = 1.2)
  {
    auto rng = std::mt19937(seed);
    auto posDist = std::uniform_real_distribution<double>(0.0, spaceMax - 0.1);
    auto sizeDist = std::uniform_real_distribution<double>(0.05, sizeMax);
    vector<BoundingBox3D> boxes(count);
    for (std::size_t i = 0; i < count; ++i)
    {
      for (dim_t d = 0; d < 3; ++d)
      {
        boxes[i].Min[d] = posDist(rng);
        boxes[i].Max[d] = std::min(boxes[i].Min[d] + sizeDist(rng), spaceMax);
      }
    }
    return boxes;
  }

  static void AssertPairsMatch(vector<std::pair<EntityID, EntityID>> actual, vector<std::pair<EntityID, EntityID>> const& expected, bool expectCanonical)
  {
    if (expectCanonical)
    {
      for (auto const& [a, b] : actual)
        EXPECT_TRUE(a < b);
    }
    std::ranges::sort(actual);
    EXPECT_EQ(expected.size(), actual.size());
    EXPECT_TRUE((actual == expected));
  }

  TEST(CollisionDetectionTests, StaticBVH_2AryAnd8Ary_SelfAndCross_SeqAndPar)
  {
    auto const boxesL = GenerateRandomBoxes3D(2200, 101, 20.0, 1.0);
    auto const boxesR = GenerateRandomBoxes3D(2200, 202, 20.0, 1.0);
    auto const expectedSelf = BruteForceBoxSelf(boxesL);
    auto const expectedCross = BruteForceBoxCross(boxesL, boxesR);

    // Binary BVH (CHILD_NUM = 2)
    {
      auto const bvhL = StaticBVHBox3D(boxesL, 8);
      auto const bvhR = StaticBVHBox3D(boxesR, 8);

      AssertPairsMatch(bvhL.CollisionDetection(boxesL), expectedSelf, true);
      AssertPairsMatch(bvhL.template CollisionDetection<ParExec>(boxesL), expectedSelf, true);
      AssertPairsMatch(StaticBVHBox3D::CollisionDetection(bvhL, boxesL, bvhR, boxesR), expectedCross, false);
      AssertPairsMatch(StaticBVHBox3D::template CollisionDetection<ParExec>(bvhL, boxesL, bvhR, boxesR), expectedCross, false);

      // Zero-overhead lambda detector filter
      auto const evenOnly = [](EntityID a, EntityID b) noexcept { return ((a + b) % 2) == 0; };
      vector<std::pair<EntityID, EntityID>> expectedFiltered;
      for (auto const& p : expectedSelf)
        if (evenOnly(p.first, p.second))
          expectedFiltered.push_back(p);
      AssertPairsMatch(bvhL.CollisionDetection(boxesL, evenOnly), expectedFiltered, true);
      AssertPairsMatch(bvhL.CollisionDetection(boxesL, evenOnly, StaticBVHBox3D::GA::BASE_TOLERANCE, PAR_EXEC), expectedFiltered, true);
    }

    // 8-ary BVH (CHILD_NUM = 8)
    {
      auto const bvhL = StaticBVHNBoxND<3, 8>(boxesL, 12);
      auto const bvhR = StaticBVHNBoxND<3, 8>(boxesR, 12);

      AssertPairsMatch(bvhL.CollisionDetection(boxesL), expectedSelf, true);
      AssertPairsMatch(bvhL.template CollisionDetection<ParExec>(boxesL), expectedSelf, true);
      AssertPairsMatch(StaticBVHNBoxND<3, 8>::CollisionDetection(bvhL, boxesL, bvhR, boxesR), expectedCross, false);
      AssertPairsMatch(StaticBVHNBoxND<3, 8>::template CollisionDetection<ParExec>(bvhL, boxesL, bvhR, boxesR), expectedCross, false);
    }
  }

  TEST(CollisionDetectionTests, LooseAndRegularOctrees_AllStorageModes_SelfAndCross)
  {
    auto const boxesL = GenerateRandomBoxes3D(600, 303);
    auto const boxesR = GenerateRandomBoxes3D(600, 404);
    auto const expectedSelf = BruteForceBoxSelf(boxesL);
    auto const expectedCross = BruteForceBoxCross(boxesL, boxesR);

    auto const testTreeType = [&]<typename TTree>(depth_t maxDepth, std::size_t maxElem) {
      auto const treeL = TTree(boxesL, maxDepth, std::nullopt, maxElem);
      auto const treeR = TTree(boxesR, maxDepth, std::nullopt, maxElem);

      AssertPairsMatch(treeL.CollisionDetection(boxesL), expectedSelf, true);
      AssertPairsMatch(treeL.template CollisionDetection<ParExec>(boxesL), expectedSelf, true);
      AssertPairsMatch(TTree::CollisionDetection(treeL, boxesL, treeR, boxesR), expectedCross, false);
      AssertPairsMatch(TTree::template CollisionDetection<ParExec>(treeL, boxesL, treeR, boxesR), expectedCross, false);
    };

    // Dynamic Loose: MBR, MinPoint, None
    testTreeType.template operator()<OrthoTreeBoxND<3, true, double, true, NodeGeometryStorage::MBR>>(6, 8);
    testTreeType.template operator()<OrthoTreeBoxND<3, true, double, true, NodeGeometryStorage::MinPoint>>(6, 8);
    testTreeType.template operator()<OrthoTreeBoxND<3, true, double, true, NodeGeometryStorage::None>>(6, 8);

    // Dynamic Regular (exercises fat internal nodes -> in-place mini-BVH bucketizing)
    testTreeType.template operator()<OrthoTreeBoxND<3, false, double, true, NodeGeometryStorage::MBR>>(4, 8);
    testTreeType.template operator()<OrthoTreeBoxND<3, false, double, true, NodeGeometryStorage::MinPoint>>(4, 8);

    // Static Loose & Regular
    testTreeType.template operator()<StaticOrthoTreeBoxND<3, true, double, true, NodeGeometryStorage::MBR>>(6, 8);
    testTreeType.template operator()<StaticOrthoTreeBoxND<3, true, double, true, NodeGeometryStorage::MinPoint>>(6, 8);
    testTreeType.template operator()<StaticOrthoTreeBoxND<3, false, double, true, NodeGeometryStorage::MBR>>(4, 8);
  }

  TEST(CollisionDetectionTests, DynamicLooseOctree_PostErase_StaleMBR)
  {
    auto boxes = GenerateRandomBoxes3D(300, 505);
    auto tree = OctreeBoxM(boxes, 6, std::nullopt, 6);
    for (std::size_t i = 0; i < 150; ++i)
      EXPECT_TRUE(tree.Erase(EntityID(0)));

    auto const expected = BruteForceBoxSelf(tree.GetData());
    AssertPairsMatch(tree.CollisionDetection(), expected, true);
    AssertPairsMatch(tree.template CollisionDetection<ParExec>(), expected, true);
  }

  TEST(CollisionDetectionTests, PointTrees_ZeroAndPositiveTolerance_BoundaryAndBVH)
  {
    // Includes identical points and points straddling x=0.5 / y=0.5 / z=0.5 octree splitting planes within tolerance
    vector<Point3D> pointsL = {
      { 0.5 - 0.004, 0.5,         0.5 },
      { 0.5 + 0.004, 0.5,         0.5 },
      { 0.2,         0.5 - 0.003, 0.2 },
      { 0.2,         0.5 + 0.003, 0.2 },
      { 0.75,        0.75,        0.75 },
      { 0.75,        0.75,        0.75 }, // exact duplicate
      { 0.0,         0.0,         0.0 },
      { 1.0,         1.0,         1.0 },
    };
    auto rng = std::mt19937(606);
    auto dist = std::uniform_real_distribution<double>(0.0, 1.0);
    for (int i = 0; i < 600; ++i)
      pointsL.push_back({ dist(rng), dist(rng), dist(rng) });

    vector<Point3D> pointsR = {
      { 0.5 + 0.001, 0.5,  0.5 },
      { 0.75,        0.75, 0.75 },
      { 0.2,         0.5,  0.2 },
    };
    for (int i = 0; i < 300; ++i)
      pointsR.push_back({ dist(rng), dist(rng), dist(rng) });

    for (double tol : { 0.0, 0.01, 0.05 })
    {
      auto const expectedSelf = BruteForcePointSelf(pointsL, tol);
      auto const expectedCross = BruteForcePointCross(pointsL, pointsR, tol);

      // Regular Dynamic OctreePoint
      {
        auto const treeL = OctreePoint(pointsL, 6, std::nullopt, 4);
        auto const treeR = OctreePoint(pointsR, 6, std::nullopt, 4);
        AssertPairsMatch(treeL.CollisionDetection(pointsL, tol), expectedSelf, true);
        AssertPairsMatch(treeL.CollisionDetection(pointsL, tol, PAR_EXEC), expectedSelf, true);
        AssertPairsMatch(OctreePoint::CollisionDetection(treeL, pointsL, treeR, pointsR, tol), expectedCross, false);
        AssertPairsMatch(OctreePoint::CollisionDetection(treeL, pointsL, treeR, pointsR, tol, PAR_EXEC), expectedCross, false);
      }

      // Static OrthoTreePoint
      {
        auto const treeL = StaticOrthoTreePointND<3>(pointsL, 6, std::nullopt, 4);
        auto const treeR = StaticOrthoTreePointND<3>(pointsR, 6, std::nullopt, 4);
        AssertPairsMatch(treeL.CollisionDetection(pointsL, tol), expectedSelf, true);
        AssertPairsMatch(treeL.CollisionDetection(pointsL, tol, PAR_EXEC), expectedSelf, true);
        AssertPairsMatch(StaticOrthoTreePointND<3>::CollisionDetection(treeL, pointsL, treeR, pointsR, tol), expectedCross, false);
      }

      // StaticBVHPoint
      {
        auto const bvhL = StaticBVHPoint3D(pointsL, 4);
        auto const bvhR = StaticBVHPoint3D(pointsR, 4);
        AssertPairsMatch(bvhL.CollisionDetection(pointsL, tol), expectedSelf, true);
        AssertPairsMatch(bvhL.CollisionDetection(pointsL, tol, PAR_EXEC), expectedSelf, true);
        AssertPairsMatch(StaticBVHPoint3D::CollisionDetection(bvhL, pointsL, bvhR, pointsR, tol), expectedCross, false);
        AssertPairsMatch(StaticBVHPoint3D::CollisionDetection(bvhL, pointsL, bvhR, pointsR, tol, PAR_EXEC), expectedCross, false);
      }
    }
  }

  TEST(CollisionDetectionTests, EmptySingleAndDisjointTrees)
  {
    vector<BoundingBox3D> const emptyBoxes;
    vector<BoundingBox3D> const singleBox = { { { 0.0, 0.0, 0.0 }, { 1.0, 1.0, 1.0 } } };

    // Empty default-constructed & empty-created trees must not crash
    {
      StaticBVHBox3D emptyBvh;
      EXPECT_TRUE(emptyBvh.CollisionDetection(emptyBoxes).empty());
      EXPECT_TRUE(emptyBvh.template CollisionDetection<ParExec>(emptyBoxes).empty());
      EXPECT_TRUE(StaticBVHBox3D::CollisionDetection(emptyBvh, emptyBoxes, emptyBvh, emptyBoxes).empty());

      StaticOrthoTreeBoxND<3> emptyStaticOt;
      EXPECT_TRUE(emptyStaticOt.CollisionDetection(emptyBoxes).empty());
      EXPECT_TRUE(StaticOrthoTreeBoxND<3>::CollisionDetection(emptyStaticOt, emptyBoxes, emptyStaticOt, emptyBoxes).empty());

      OctreeBox emptyDynOt;
      EXPECT_TRUE(emptyDynOt.CollisionDetection(emptyBoxes).empty());
      EXPECT_TRUE(OctreeBox::CollisionDetection(emptyDynOt, emptyBoxes, emptyDynOt, emptyBoxes).empty());

      StaticBVHBox3D singleBvh(singleBox);
      EXPECT_TRUE(singleBvh.CollisionDetection(singleBox).empty());
      EXPECT_TRUE(StaticBVHBox3D::CollisionDetection(emptyBvh, emptyBoxes, singleBvh, singleBox).empty());
    }

    // Disjoint trees early-exit cleanly
    {
      auto boxesL = GenerateRandomBoxes3D(600, 707, 10.0, 1.0);
      auto boxesR = GenerateRandomBoxes3D(600, 808, 10.0, 1.0);
      for (auto& b : boxesR)
      {
        for (dim_t d = 0; d < 3; ++d)
        {
          b.Min[d] += 100.0;
          b.Max[d] += 100.0;
        }
      }
      auto const bvhL = StaticBVHBox3D(boxesL);
      auto const bvhR = StaticBVHBox3D(boxesR);
      EXPECT_TRUE(StaticBVHBox3D::CollisionDetection(bvhL, boxesL, bvhR, boxesR).empty());
      EXPECT_TRUE(StaticBVHBox3D::template CollisionDetection<ParExec>(bvhL, boxesL, bvhR, boxesR).empty());
    }
  }

  TEST(CollisionDetectionTests, CoincidentCluster_HighDim_AndMapKeyed)
  {
    // Unsplittable coincident cluster >= COLLISION_PARALLEL_MIN_ENTITIES (exercises LeafSelfChunk & LeafCrossChunk under ParExec)
    {
      constexpr std::size_t kCluster = 300;
      constexpr std::size_t kDisjoint = 1800;
      vector<BoundingBox3D> boxes;
      boxes.reserve(kCluster + kDisjoint);
      for (std::size_t i = 0; i < kCluster; ++i)
        boxes.push_back(BoundingBox3D{ { 1.0, 1.0, 1.0 }, { 2.0, 2.0, 2.0 } });
      for (std::size_t i = 0; i < kDisjoint; ++i)
      {
        double const x = 10.0 + static_cast<double>(i) * 2.0;
        boxes.push_back(BoundingBox3D{ { x, 0.0, 0.0 }, { x + 0.5, 0.5, 0.5 } });
      }

      auto const expectedSelfCount = kCluster * (kCluster - 1) / 2;
      auto const bvh = StaticBVHBox3D(boxes, 16);
      auto seqSelf = bvh.CollisionDetection(boxes);
      auto parSelf = bvh.template CollisionDetection<ParExec>(boxes);
      EXPECT_EQ(expectedSelfCount, seqSelf.size());
      EXPECT_EQ(expectedSelfCount, parSelf.size());
      std::ranges::sort(seqSelf);
      std::ranges::sort(parSelf);
      EXPECT_TRUE((seqSelf == parSelf));

      // Cross-tree coincident cluster >= COLLISION_PARALLEL_MIN_ENTITIES / 2 (exercises LeafCrossChunk under ParExec)
      vector<BoundingBox3D> boxesR;
      boxesR.reserve(kCluster + 800);
      for (std::size_t i = 0; i < kCluster; ++i)
        boxesR.push_back(BoundingBox3D{ { 1.0, 1.0, 1.0 }, { 2.0, 2.0, 2.0 } });
      for (std::size_t i = 0; i < 800; ++i)
      {
        double const x = 10.0 + static_cast<double>(i) * 2.0;
        boxesR.push_back(BoundingBox3D{ { x, 100.0, 0.0 }, { x + 0.5, 100.5, 0.5 } });
      }
      auto const bvhR = StaticBVHBox3D(boxesR, 16);
      auto const expectedCrossCount = kCluster * kCluster;
      auto seqCross = StaticBVHBox3D::CollisionDetection(bvh, boxes, bvhR, boxesR);
      auto parCross = StaticBVHBox3D::template CollisionDetection<ParExec>(bvh, boxes, bvhR, boxesR);
      EXPECT_EQ(expectedCrossCount, seqCross.size());
      EXPECT_EQ(expectedCrossCount, parCross.size());
      std::ranges::sort(seqCross);
      std::ranges::sort(parCross);
      EXPECT_TRUE((seqCross == parCross));
    }

    // Parallel packing (>= 4096 entities) and parallel Octree (internal ownIdx frontier split)
    {
      constexpr std::size_t kCount = 4200;
      vector<BoundingBox3D> boxes;
      boxes.reserve(kCount);
      vector<std::pair<EntityID, EntityID>> expected;
      // 2100 disjoint pairs of overlapping boxes (one straddling box per pair on x=1000 boundary)
      for (std::size_t i = 0; i < kCount / 2; ++i)
      {
        double const y = static_cast<double>(i) * 3.0;
        boxes.push_back(BoundingBox3D{ { 999.0, y, 0.0 }, { 1001.0, y + 1.0, 1.0 } });
        boxes.push_back(BoundingBox3D{ { 1000.2, y + 0.2, 0.2 }, { 1001.5, y + 1.2, 1.2 } });
        expected.emplace_back(static_cast<EntityID>(2 * i), static_cast<EntityID>(2 * i + 1));
      }

      auto const regTree = OrthoTreeBoxND<3, false>(boxes, 5, std::nullopt, 8);
      AssertPairsMatch(regTree.CollisionDetection(boxes), expected, true);
      AssertPairsMatch(regTree.template CollisionDetection<ParExec>(boxes), expected, true);

      auto const looseTree = OctreeBox(boxes, 5, std::nullopt, 8);
      AssertPairsMatch(looseTree.CollisionDetection(boxes), expected, true);
      AssertPairsMatch(looseTree.template CollisionDetection<ParExec>(boxes), expected, true);
    }

    // Flat zero-thickness and NaN boxes must never falsely report overlap
    {
      auto const qnan = std::numeric_limits<double>::quiet_NaN();
      auto const flatA = BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 1.0, 1.0, 0.0 } };
      auto const flatB = BoundingBox3D{ { 0.5, 0.5, 0.0 }, { 1.5, 1.5, 0.0 } };
      auto const nanBox = BoundingBox3D{ { qnan, 0.0, 0.0 }, { 1.0, 1.0, 1.0 } };
      EXPECT_FALSE(GeneralGeometryAdapterND<3>::AreBoxesOverlappedStrict(flatA, flatB, 0.0));
      EXPECT_FALSE(GeneralGeometryAdapterND<3>::AreBoxesOverlappedStrict(nanBox, flatA, 0.0));

      // NaN tolerance must never falsely report point or box collisions
      vector<Point3D> const dupPts = { { 1.0, 1.0, 1.0 }, { 1.0, 1.0, 1.0 } };
      auto const ptTree = OctreePoint(dupPts, 4, std::nullopt, 4);
      EXPECT_TRUE(ptTree.CollisionDetection(dupPts, qnan).empty());
      EXPECT_TRUE(OctreePoint::CollisionDetection(ptTree, dupPts, ptTree, dupPts, qnan).empty());

      using GA3D = GeneralGeometryAdapterND<3>;
      BoundingBox3D const nanBox3D{ { qnan, 0.0, 0.0 }, { qnan, 1.0, 1.0 } };
      EXPECT_FALSE((GA3D::IsPointWithinBoxDistance(Point3D{ 0.5, 0.5, 0.5 }, nanBox3D, 1.0)));
      EXPECT_FALSE((GA3D::IsPointWithinBoxDistance(Point3D{ 0.5, 0.5, 0.5 }, BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 1.0, 1.0, 1.0 } }, qnan)));
    }

    // High-D (6D: exercises !SHOULD_CACHE_COLLISION_GEOMETRY_INLINE indirect fallback)
    {
      auto rng = std::mt19937(909);
      auto dist = std::uniform_real_distribution<double>(0.0, 4.0);
      vector<BoundingBoxND<6>> boxes6D(120);
      for (auto& b : boxes6D)
      {
        for (dim_t d = 0; d < 6; ++d)
        {
          b.Min[d] = dist(rng);
          b.Max[d] = b.Min[d] + 1.5;
        }
      }
      auto const expected = BruteForceBoxSelf(boxes6D);
      auto const bvh6D = StaticBVHBoxND<6>(boxes6D, 8);
      AssertPairsMatch(bvh6D.CollisionDetection(boxes6D), expected, true);
    }

    // EntityKeyed unordered_map (>= COLLISION_PARALLEL_MIN_ENTITIES to exercise parallel map path)
    {
      std::unordered_map<EntityID, BoundingBox3D> mapBoxes;
      vector<std::pair<EntityID, EntityID>> expected;
      for (std::size_t i = 0; i < 1100; ++i)
      {
        double const x = static_cast<double>(i) * 5.0;
        auto const idA = EntityID(1000 + 2 * i * 3);
        auto const idB = EntityID(1000 + (2 * i + 1) * 3);
        mapBoxes.emplace(idA, BoundingBox3D{ { x, 0.0, 0.0 }, { x + 2.0, 2.0, 2.0 } });
        mapBoxes.emplace(idB, BoundingBox3D{ { x + 1.0, 0.5, 0.5 }, { x + 3.0, 2.5, 2.5 } });
        expected.emplace_back(idA, idB);
      }

      auto const tree = OctreeBoxMap(mapBoxes, 5, std::nullopt, 6);
      AssertPairsMatch(tree.CollisionDetection(mapBoxes), expected, true);
      AssertPairsMatch(tree.template CollisionDetection<ParExec>(mapBoxes), expected, true);
    }

    // Non-default-constructible trivially-copyable EntityID (StrongEntityID; 8 pts -> 8*8 > 32 exercises filtered std::optional buffer)
    {
      using EntityAdapterFlexibilityTest::StrongEntityID;
      using EntityAdapterFlexibilityTest::StrongIDEntityAdapter;
      using EntityAdapterFlexibilityTest::StrongIDOctreeCore;

      StrongIDEntityAdapter::EntityContainer strongPts;
      strongPts.emplace(StrongEntityID(10), Point3D{ 0.5, 0.5, 0.5 });
      strongPts.emplace(StrongEntityID(20), Point3D{ 0.5, 0.5, 0.5 });
      strongPts.emplace(StrongEntityID(30), Point3D{ 2.0, 0.0, 0.0 });
      strongPts.emplace(StrongEntityID(40), Point3D{ 3.0, 0.0, 0.0 });
      strongPts.emplace(StrongEntityID(50), Point3D{ 4.0, 0.0, 0.0 });
      strongPts.emplace(StrongEntityID(60), Point3D{ 5.0, 0.0, 0.0 });
      strongPts.emplace(StrongEntityID(70), Point3D{ 6.0, 0.0, 0.0 });
      strongPts.emplace(StrongEntityID(80), Point3D{ 9.0, 9.0, 9.0 });

      auto const strongTree = StrongIDOctreeCore(strongPts, 4, std::nullopt, 16);
      auto const selfHits = strongTree.CollisionDetection(strongPts, 0.01);
      EXPECT_EQ(std::size_t(1), selfHits.size());
      EXPECT_TRUE((selfHits[0].first == StrongEntityID(10) && selfHits[0].second == StrongEntityID(20)));

      auto const crossHits = StrongIDOctreeCore::CollisionDetection(strongTree, strongPts, strongTree, strongPts, 0.01);
      EXPECT_EQ(std::size_t(10), crossHits.size());
    }

    // Custom EntityAdapter whose GetGeometry returns BoundingBox3D by value (no dangling reference UB)
    {
      struct ValueBoxAdapter : public BoxEntitySpanAdapter<BoundingBox3D>
      {
        static constexpr Geometry GetGeometry(EntityContainerView entities, EntityID entityID) noexcept { return entities[entityID]; }
        static constexpr Geometry GetGeometry(Entity const& entity) noexcept { return entity; }
      };
      using ValueBoxTree = OrthoTreeBase<ValueBoxAdapter, GeneralGeometryAdapterND<3>, BoxConfiguration<true>>;

      auto const boxesL = GenerateRandomBoxes3D(64, 1212);
      auto const boxesR = GenerateRandomBoxes3D(64, 1313);
      auto const treeL = ValueBoxTree(boxesL, 5, std::nullopt, 6);
      auto const treeR = ValueBoxTree(boxesR, 5, std::nullopt, 6);

      AssertPairsMatch(treeL.CollisionDetection(boxesL), BruteForceBoxSelf(boxesL), true);
      AssertPairsMatch(ValueBoxTree::CollisionDetection(treeL, boxesL, treeR, boxesR), BruteForceBoxCross(boxesL, boxesR), false);
    }
  }

  TEST(CollisionDetectionTests, Regression_NodeBoxRounding_OutOfSpace_NegativeTol_NullDetector_Managed)
  {
    // 1. GetNodeBox Min + (Max - Min) rounding shrinkage on extreme coordinates
    {
      vector<BoundingBox3D> const boxesL = {
        { { -1.0e10, 0.0, 0.0 }, { 1.0e-6, 1.0, 1.0 } }
      };
      vector<BoundingBox3D> const boxesR = {
        { { 1.0e-7, 0.0, 0.0 }, { 1.0, 1.0, 1.0 } }
      };
      auto const bvhL = StaticBVHBox3D(boxesL, 4);
      auto const bvhR = StaticBVHBox3D(boxesR, 4);
      auto const expected = BruteForceBoxCross(boxesL, boxesR);
      EXPECT_EQ(std::size_t(1), expected.size());
      AssertPairsMatch(StaticBVHBox3D::CollisionDetection(bvhL, boxesL, bvhR, boxesR), expected, false);

      vector<Point3D> const ptsL = {
        { -1.0e10, 0.0, 0.0 },
        { 1.0e-6,  0.0, 0.0 }
      };
      vector<Point3D> const ptsR = {
        { 1.0e-6, 0.0, 0.0 }
      };
      auto const ptBvhL = StaticBVHPoint3D(ptsL, 4);
      auto const ptBvhR = StaticBVHPoint3D(ptsR, 4);
      auto const expectedPt = BruteForcePointCross(ptsL, ptsR, 0.0);
      EXPECT_EQ(std::size_t(1), expectedPt.size());
      AssertPairsMatch(StaticBVHPoint3D::CollisionDetection(ptBvhL, ptsL, ptBvhR, ptsR, 0.0), expectedPt, false);
    }

    // 2. Out-of-space root entities with NodeGeometryStorage::MinPoint (unexpanded static root box)
    {
      vector<Point3D> const ptsL = {
        { 1.0,  1.0,  1.0  },
        { 2.0,  2.0,  2.0  },
        { 3.0,  3.0,  3.0  },
        { 4.0,  4.0,  4.0  },
        { 5.0,  5.0,  5.0  },
        { 50.0, 50.0, 50.0 } // out-of-space -> stored in root
      };
      vector<Point3D> const ptsR = {
        { 41.0, 41.0, 41.0 },
        { 42.0, 42.0, 42.0 },
        { 43.0, 43.0, 43.0 },
        { 44.0, 44.0, 44.0 },
        { 45.0, 45.0, 45.0 },
        { 50.0, 50.0, 50.0 }
      };
      auto const expectedPt = BruteForcePointCross(ptsL, ptsR, 0.0);
      EXPECT_EQ(std::size_t(1), expectedPt.size());

      // Single-leaf StaticOrthoTreePoint (MinPoint, unexpanded nominal root box, nB > 4 exercises leaf filter)
      auto const staticPtL = StaticOrthoTreePointND<3>(ptsL, 4, BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } }, 8);
      auto const staticPtR = StaticOrthoTreePointND<3>(ptsR, 4, BoundingBox3D{ { 40.0, 40.0, 40.0 }, { 60.0, 60.0, 60.0 } }, 8);
      AssertPairsMatch(StaticOrthoTreePointND<3>::CollisionDetection(staticPtL, ptsL, staticPtR, ptsR, 0.0), expectedPt, false);

      // Multi-level Dynamic OctreePoint (MinPoint)
      auto const dynPtL = OctreePoint(ptsL, 4, BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } }, 2);
      auto const dynPtR = OctreePoint(ptsR, 4, BoundingBox3D{ { 40.0, 40.0, 40.0 }, { 60.0, 60.0, 60.0 } }, 2);
      AssertPairsMatch(OctreePoint::CollisionDetection(dynPtL, ptsL, dynPtR, ptsR, 0.0), expectedPt, false);

      // Multi-level StaticOrthoTreeBox with NodeGeometryStorage::MinPoint (out-of-space box stored in root)
      vector<BoundingBox3D> const oosBoxesL = {
        { { 1.0,  1.0,  1.0  }, { 2.0,  2.0,  2.0  } },
        { { 3.0,  3.0,  3.0  }, { 4.0,  4.0,  4.0  } },
        { { 5.0,  5.0,  5.0  }, { 6.0,  6.0,  6.0  } },
        { { 50.0, 50.0, 50.0 }, { 52.0, 52.0, 52.0 } } // out-of-space -> stored in root
      };
      vector<BoundingBox3D> const oosBoxesR = {
        { { 41.0, 41.0, 41.0 }, { 42.0, 42.0, 42.0 } },
        { { 43.0, 43.0, 43.0 }, { 44.0, 44.0, 44.0 } },
        { { 51.0, 51.0, 51.0 }, { 53.0, 53.0, 53.0 } }
      };
      using StaticBoxMinPt = StaticOrthoTreeBoxND<3, false, double, true, NodeGeometryStorage::MinPoint>;
      auto const staticBoxL = StaticBoxMinPt(oosBoxesL, 4, BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 10.0, 10.0, 10.0 } }, 2);
      auto const staticBoxR = StaticBoxMinPt(oosBoxesR, 4, BoundingBox3D{ { 40.0, 40.0, 40.0 }, { 60.0, 60.0, 60.0 } }, 2);
      auto const expectedBox = BruteForceBoxCross(oosBoxesL, oosBoxesR);
      EXPECT_EQ(std::size_t(1), expectedBox.size());
      AssertPairsMatch(StaticBoxMinPt::CollisionDetection(staticBoxL, oosBoxesL, staticBoxR, oosBoxesR), expectedBox, false);
    }

    // 3. Negative tolerance for touching / near-touching Box trees (self and cross, BVH and non-loose Octree)
    {
      vector<BoundingBox3D> const boxes = {
        { { 0.0, 0.0, 0.0 }, { 1.0, 1.0, 1.0 } },
        { { 1.0, 0.0, 0.0 }, { 2.0, 1.0, 1.0 } }, // face-touching at x=1
        { { 2.005, 0.0, 0.0 }, { 3.0, 1.0, 1.0 } } // separated by 0.005 < 0.01
      };
      constexpr double negTol = -0.01;
      auto const expectedSelf = BruteForceBoxSelf(boxes, negTol);
      EXPECT_EQ(std::size_t(2), expectedSelf.size());

      auto const bvh = StaticBVHBox3D(boxes, 1);
      AssertPairsMatch(bvh.CollisionDetection(boxes, negTol), expectedSelf, true);

      auto const regTree = OrthoTreeBoxND<3, false>(boxes, 4, BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 4.0, 4.0, 4.0 } }, 1);
      AssertPairsMatch(regTree.CollisionDetection(boxes, negTol), expectedSelf, true);

      vector<BoundingBox3D> const boxesR = {
        { { 1.0, 0.0, 0.0 }, { 2.0, 1.0, 1.0 } }
      };
      auto const regTreeR = OrthoTreeBoxND<3, false>(boxesR, 4, BoundingBox3D{ { 0.0, 0.0, 0.0 }, { 4.0, 4.0, 4.0 } }, 1);
      auto const expectedCross = BruteForceBoxCross(boxes, boxesR, negTol);
      AssertPairsMatch(OrthoTreeBoxND<3, false>::CollisionDetection(regTree, boxes, regTreeR, boxesR, negTol), expectedCross, false);
    }

    // 4. Empty FCollisionDetector / null function pointer / std::nullopt / nullptr must never terminate, plus Managed overloads
    {
      auto const boxesL = GenerateRandomBoxes3D(80, 1414);
      auto const boxesR = GenerateRandomBoxes3D(80, 1515);
      auto const expectedSelf = BruteForceBoxSelf(boxesL);
      auto const expectedCross = BruteForceBoxCross(boxesL, boxesR);
      auto const tol = OctreeBox::GA::BASE_TOLERANCE;

      using FnPtr = bool (*)(EntityID, EntityID);
      FnPtr const nullFnPtr = nullptr;
      OctreeBox::FCollisionDetector const emptyStdFn{};
      std::optional<OctreeBox::FCollisionDetector> const engagedEmptyStdFn{ OctreeBox::FCollisionDetector{} };

      auto const coreL = OctreeBox(boxesL, 5, std::nullopt, 6);
      auto const coreR = OctreeBox(boxesR, 5, std::nullopt, 6);

      AssertPairsMatch(coreL.CollisionDetection(boxesL, emptyStdFn, tol), expectedSelf, true);
      AssertPairsMatch(coreL.CollisionDetection(boxesL, engagedEmptyStdFn, tol), expectedSelf, true);
      AssertPairsMatch(coreL.CollisionDetection(boxesL, nullFnPtr, tol), expectedSelf, true);
      AssertPairsMatch(coreL.CollisionDetection(boxesL, std::nullopt, tol), expectedSelf, true);
      AssertPairsMatch(coreL.CollisionDetection(boxesL, nullptr, tol), expectedSelf, true);

      AssertPairsMatch(OctreeBox::CollisionDetection(coreL, boxesL, coreR, boxesR, tol, emptyStdFn), expectedCross, false);
      AssertPairsMatch(OctreeBox::CollisionDetection(coreL, boxesL, coreR, boxesR, tol, engagedEmptyStdFn), expectedCross, false);
      AssertPairsMatch(OctreeBox::CollisionDetection(coreL, boxesL, coreR, boxesR, tol, nullFnPtr), expectedCross, false);
      AssertPairsMatch(OctreeBox::CollisionDetection(coreL, boxesL, coreR, boxesR, tol, nullptr), expectedCross, false);

      // OrthoTreeManaged self, cross, static cross, explicit execMode, and lambda overloads
      auto const managedL = OctreeBoxM(boxesL, 5, std::nullopt, 6);
      auto const managedR = OctreeBoxM(boxesR, 5, std::nullopt, 6);
      auto const oddOnly = [](EntityID a, EntityID b) noexcept { return ((a + b) % 2) == 1; };

      vector<std::pair<EntityID, EntityID>> expectedSelfFiltered;
      for (auto const& p : expectedSelf)
        if (oddOnly(p.first, p.second))
          expectedSelfFiltered.push_back(p);

      vector<std::pair<EntityID, EntityID>> expectedCrossFiltered;
      for (auto const& p : expectedCross)
        if (oddOnly(p.first, p.second))
          expectedCrossFiltered.push_back(p);

      AssertPairsMatch(managedL.CollisionDetection(tol, PAR_EXEC), expectedSelf, true);
      AssertPairsMatch(managedL.CollisionDetection(tol, emptyStdFn), expectedSelf, true);
      AssertPairsMatch(managedL.CollisionDetection(tol, engagedEmptyStdFn), expectedSelf, true);
      AssertPairsMatch(managedL.CollisionDetection(tol, oddOnly, PAR_EXEC), expectedSelfFiltered, true);

      AssertPairsMatch(managedL.CollisionDetection(managedR), expectedCross, false);
      AssertPairsMatch(managedL.CollisionDetection(managedR, tol, PAR_EXEC), expectedCross, false);
      AssertPairsMatch(managedL.CollisionDetection(managedR, tol, oddOnly, PAR_EXEC), expectedCrossFiltered, false);
      AssertPairsMatch(OctreeBoxM::CollisionDetection(managedL, managedR, tol, PAR_EXEC), expectedCross, false);
      AssertPairsMatch(OctreeBoxM::CollisionDetection(managedL, managedR, tol, oddOnly, PAR_EXEC), expectedCrossFiltered, false);
    }
  }
} // namespace CollisionDetectionTests
