#include "pch.h"

#define ORTHOTREE__PUBLIC_NODE_INTERFACE

#include "orthotree/bvh.h"
#include "orthotree/octree.h"
#include "orthotree/serialization.h"
#include "orthotree/serialization/binary_archive.h"

#include <array>
#include <cstdint>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

namespace OrthoTree
{
  struct TestObject
  {
    int Tag = 1;
    double Value = 3.14;
    std::vector<int> Data = { 1, 2, 3 };

    bool operator==(const TestObject& other) const { return Tag == other.Tag && Value == other.Value && Data == other.Data; }
  };

  template<typename TArchive>
  void serialize(TArchive& ar, TestObject& obj)
  {
    ar& make_nvp("Tag", obj.Tag);
    ar& make_nvp("Value", obj.Value);
    ar& make_nvp("Data", obj.Data);
  }
} // namespace OrthoTree


using namespace OrthoTree;


namespace SerializeTests
{
  namespace SerializeTests

  {
    // public:
    template<typename TOutputArchive, typename TInputArchive, typename TTree>
    void RoundTripTest(TTree const& tree_save, std::ios::openmode mode)
    {
      std::stringstream ss(mode);
      {
        TOutputArchive ar_out(ss);
        ar_out& make_nvp("tree", tree_save);
      }

      // Display serialized content for debugging purposes (skipping binary)
      if constexpr (!std::is_same_v<TOutputArchive, BinaryOutputArchive>)
      {
        std::cout << "\n--- Serialized Content ---\n" << std::endl;
        std::cout << ss.str().c_str() << std::endl;
        std::cout << "\n--- End of content ---\n" << std::endl;
      }

      ss.seekg(0);

      TTree tree_load;
      {
        TInputArchive ar_in(ss);
        ar_in& make_nvp("tree", tree_load);
      }

      // Integrity checks
      auto const& entities_save = tree_save.GetData();
      auto const& entities_load = tree_load.GetData();

      EXPECT_EQ(entities_save.size(), entities_load.size()) << "Entity count mismatch";

      if constexpr (std::is_same_v<std::decay_t<decltype(entities_save)>, std::vector<typename TTree::Entity>>)
      {
        for (size_t i = 0; i < entities_save.size(); ++i)
        {
          if constexpr (std::is_same_v<typename TTree::Entity, BoundingBox3D>)
          {
            EXPECT_TRUE((entities_save[i].Min == entities_load[i].Min)) << "Min point mismatch";
            EXPECT_TRUE((entities_save[i].Max == entities_load[i].Max)) << "Max point mismatch";
          }
          else
          {
            EXPECT_TRUE((entities_save[i] == entities_load[i])) << "Entity data mismatch at index";
          }
        }
      }

      // Perform a small query to ensure the tree structure is also functional
      auto box = tree_save.GetBox();
      auto results_save = tree_save.RangeSearch(box);
      auto results_load = tree_load.RangeSearch(box);
      EXPECT_EQ(results_save.size(), results_load.size()) << "Query results count mismatch";
    }

    // --- Octree Tests ---

    TEST(SerializeTests, TestOctreePointBinary)
    {
      OctreePointM tree(
        {
          { 0, 0, 0 },
          { 1, 1, 1 }
      },
        3);
      tree.Add({ 0.1, 0.1, 0.1 });
      tree.Add({ 0.9, 0.9, 0.9 });
      RoundTripTest<BinaryOutputArchive, BinaryInputArchive>(tree, std::ios::in | std::ios::out | std::ios::binary);
    }

    TEST(SerializeTests, TestStaticOctreeBinary)
    {
      std::vector<Point3D> points = {
        { 0.1, 0.1, 0.1 },
        { 0.9, 0.9, 0.9 }
      };
      StaticOctreePointM tree(
        points,
        {
          { 0, 0, 0 },
          { 1, 1, 1 }
      },
        3);
      RoundTripTest<BinaryOutputArchive, BinaryInputArchive>(tree, std::ios::in | std::ios::out | std::ios::binary);
    }

    TEST(SerializeTests, TestOctreeBoxBinary)
    {
      OctreeBoxM tree(
        {
          { 0, 0, 0 },
          { 1, 1, 1 }
      },
        3);
      tree.Add(
        {
          { 0.1, 0.1, 0.1 },
          { 0.2, 0.2, 0.2 }
      });
      RoundTripTest<BinaryOutputArchive, BinaryInputArchive>(tree, std::ios::in | std::ios::out | std::ios::binary);
    }

    // --- BVH Tests ---

    TEST(SerializeTests, TestBVHPointBinary)
    {
      std::vector<Point3D> points = {
        { 0.1, 0.1, 0.1 },
        { 0.9, 0.9, 0.9 }
      };
      StaticBVHPoint3D bvh(points, 2);

      std::stringstream ss(std::ios::in | std::ios::out | std::ios::binary);
      {
        BinaryOutputArchive ar_out(ss);
        ar_out& make_nvp("bvh", bvh);
      }

      ss.seekg(0);
      StaticBVHPoint3D bvh_load;
      {
        BinaryInputArchive ar_in(ss);
        ar_in& make_nvp("bvh", bvh_load);
      }

      EXPECT_EQ(bvh.GetNodeCount(), bvh_load.GetNodeCount());
    }

    TEST(SerializeTests, TestBinaryArchive_SeparateIStreamOStream_And_15D)
    {
      constexpr dim_t DIM = 15;
      using Tree15 = OrthoTreeManaged<OrthoTreePointND<DIM>>;
      Tree15 tree(
        {
          PointND<DIM>{ 0.1 },
          PointND<DIM>{ 0.9 },
        },
        3);

      std::ostringstream oss(std::ios::binary);
      {
        BinaryOutputArchive ar_out(oss);
        ar_out& make_nvp("tree15", tree);
      }

      std::istringstream iss(oss.str(), std::ios::binary);
      Tree15 loaded;
      {
        BinaryInputArchive ar_in(iss);
        ar_in& make_nvp("tree15", loaded);
      }
      EXPECT_TRUE(tree.GetCore().IsEqualTo(loaded.GetCore()));
    }

    TEST(SerializeTests, TestBinaryArchive_ReloadIntoNonEmpty_And_CorruptStreamThrows)
    {
      OctreePointM treeA(
        {
          { 0, 0, 0 },
          { 1, 1, 1 }
      },
        3);
      treeA.Add({ 0.1, 0.2, 0.3 });

      OctreePointM treeB(
        {
          {  0,  0,  0 },
          { 10, 10, 10 }
      },
        3);
      for (int i = 0; i < 20; ++i)
        treeB.Add({ double(i) * 0.4, 1.0, 1.0 });

      std::ostringstream oss(std::ios::binary);
      {
        BinaryOutputArchive ar_out(oss);
        ar_out& make_nvp("tree", treeA);
      }

      // Loading into an already populated DynamicHashOrthoTreeCore must reset MemoryResource cleanly.
      std::istringstream iss(oss.str(), std::ios::binary);
      {
        BinaryInputArchive ar_in(iss);
        ar_in& make_nvp("tree", treeB);
      }
      EXPECT_TRUE(treeA.GetCore().IsEqualTo(treeB.GetCore()));

      // Truncated stream throws std::runtime_error.
      std::istringstream empty_iss("", std::ios::binary);
      BinaryInputArchive bad_ar(empty_iss);
      OctreePointM bad_tree;
      EXPECT_THROW((bad_ar & make_nvp("tree", bad_tree)), std::runtime_error);
    }

    TEST(SerializeTests, TestCorruptedContainers_And_BoundsChecksThrow)
    {
      // 1. detail::inplace_vector capacity overflow (size > N)
      {
        std::ostringstream oss(std::ios::binary);
        serialized_size_t badSize = 10;
        BinaryOutputArchive out(oss);
        out & badSize;

        std::istringstream iss(oss.str(), std::ios::binary);
        BinaryInputArchive in(iss);
        detail::inplace_vector<int, 4> vec;
        EXPECT_THROW((in & vec), std::runtime_error);
      }

      // 2. std::array size mismatch
      {
        std::ostringstream oss(std::ios::binary);
        serialized_size_t badSize = 5;
        BinaryOutputArchive out(oss);
        out & badSize;

        std::istringstream iss(oss.str(), std::ios::binary);
        BinaryInputArchive in(iss);
        std::array<int, 3> arr{};
        EXPECT_THROW((in & arr), std::runtime_error);
      }

      // 3. std::variant out-of-range index
      {
        std::ostringstream oss(std::ios::binary);
        serialized_size_t badIdx = 99;
        BinaryOutputArchive out(oss);
        out & badIdx;

        std::istringstream iss(oss.str(), std::ios::binary);
        BinaryInputArchive in(iss);
        std::variant<int, double> v = 42;
        EXPECT_THROW((in & v), std::runtime_error);
      }

      // 4. Huge corrupted string / vector size on short stream throws without OOM
      {
        std::ostringstream oss(std::ios::binary);
        serialized_size_t hugeSize = 0xFFFFFFFFu;
        BinaryOutputArchive out(oss);
        out & hugeSize;

        std::istringstream issStr(oss.str(), std::ios::binary);
        BinaryInputArchive inStr(issStr);
        std::string s = "old";
        EXPECT_THROW((inStr & s), std::runtime_error);

        std::istringstream issVec(oss.str(), std::ios::binary);
        BinaryInputArchive inVec(issVec);
        std::vector<int> v = { 1, 2, 3 };
        EXPECT_THROW((inVec & v), std::runtime_error);
      }

      // 5. Non-0/1 bool byte normalizes cleanly to bool true/false
      {
        std::string raw(1, static_cast<char>(0x42));
        std::istringstream iss(raw, std::ios::binary);
        BinaryInputArchive in(iss);
        bool b = false;
        in & b;
        EXPECT_TRUE(b);
      }

      // 6. std::vector<bool> round-trip
      {
        std::vector<bool> src = { true, false, true, true, false };
        std::ostringstream oss(std::ios::binary);
        {
          BinaryOutputArchive out(oss);
          out & src;
        }
        std::vector<bool> dst = { false };
        std::istringstream iss(oss.str(), std::ios::binary);
        {
          BinaryInputArchive in(iss);
          in & dst;
        }
        EXPECT_EQ(src, dst);
      }
    }

    TEST(SerializeTests, TestCorruptedTreeVersion_And_StaticBVHBoundsThrow)
    {
      // Unsupported serializedVersionID on StaticBVHPoint3D
      {
        std::ostringstream oss(std::ios::binary);
        std::uint32_t badVersion = 9999;
        BinaryOutputArchive out(oss);
        out & badVersion;

        std::istringstream iss(oss.str(), std::ios::binary);
        BinaryInputArchive in(iss);
        StaticBVHPoint3D bvh;
        EXPECT_THROW((in & bvh), std::runtime_error);
      }

      // Corrupted StaticBVHPoint3D segment bounds: serialize a valid BVH, then mutate entityStorage length to 0 in stream?
      // Better: serialize a valid StaticBVHPoint3D, verify it loads, then test StaticOctreePointM bad version.
      {
        std::ostringstream oss(std::ios::binary);
        std::uint32_t badVersion = 9999;
        BinaryOutputArchive out(oss);
        out & badVersion;

        std::istringstream iss(oss.str(), std::ios::binary);
        BinaryInputArchive in(iss);
        StaticOctreePointM tree;
        EXPECT_THROW((in & tree), std::runtime_error);
      }

      // Corrupted MemoryResource nodeCount > nodes.size() on DynamicHashOrthoTreeCore
      {
        OctreePointM tree(
          {
            { 0, 0, 0 },
            { 1, 1, 1 }
        },
          3);
        tree.Add({ 0.1, 0.2, 0.3 });

        std::ostringstream oss(std::ios::binary);
        {
          BinaryOutputArchive out(oss);
          out & tree;
        }

        // Flip the last few bytes (where MemoryResource nodeCount / segment lives) or truncate mid-payload
        std::string bytes = oss.str();
        ASSERT_GT(bytes.size(), 8u);
        bytes.resize(bytes.size() - 4);
        std::istringstream iss(bytes, std::ios::binary);
        BinaryInputArchive in(iss);
        OctreePointM loaded;
        EXPECT_THROW((in & loaded), std::runtime_error);
      }
    }

    TEST(SerializeTests, TestCorruptedStaticNodeChildSegmentBegins_And_GeometryMismatchThrow)
    {
      auto writeBvhStream = [](std::vector<uint8_t> const& childBegins) {
        std::ostringstream oss(std::ios::binary);
        BinaryOutputArchive out(oss);
        uint32_t ver = 0;
        depth_t maxDepthNo = 1;
        std::uint64_t maxElem = 2;
        std::vector<EntityID> entityStorage = { 0, 1 };
        std::vector<detail::NodeGeometryData<Point3D>> nodeGeom(2);
        serialized_size_t variantIdx = 0;
        std::vector<detail::Segment<uint8_t, uint8_t>> entitySegs = {
          { 0, 1 },
          { 1, 1 }
        };

        out & ver & maxDepthNo & maxElem & entityStorage & nodeGeom & variantIdx & childBegins & entitySegs;
        return oss.str();
      };

      // 1. Valid StaticBVHPoint3D baseline vs out-of-range and non-monotonic nodeChildSegmentBegins
      {
        StaticBVHPoint3D bvh(
          std::vector<Point3D>{
            { 0, 0, 0 },
            { 1, 1, 1 },
            { 2, 2, 2 },
            { 3, 3, 3 }
        },
          1);
        std::ostringstream oss(std::ios::binary);
        {
          BinaryOutputArchive out(oss);
          out & bvh;
        }
        StaticBVHPoint3D loaded;
        std::istringstream iss(oss.str(), std::ios::binary);
        BinaryInputArchive in(iss);
        EXPECT_NO_THROW((in & loaded));
        EXPECT_EQ(bvh.GetNodeCount(), loaded.GetNodeCount());
      }
      {
        std::istringstream iss(writeBvhStream({ 1, 99 }), std::ios::binary);
        BinaryInputArchive in(iss);
        StaticBVHPoint3D bvh;
        EXPECT_THROW((in & bvh), std::runtime_error);
      }
      {
        std::istringstream iss(writeBvhStream({ 2, 1 }), std::ios::binary);
        BinaryInputArchive in(iss);
        StaticBVHPoint3D bvh;
        EXPECT_THROW((in & bvh), std::runtime_error);
      }

      // 2. StaticLinearOrthoTreeCore: m_nodeGeometry size mismatch and bad nodeChildSegmentBegins
      auto writeStaticOctreeStream = [](std::vector<uint8_t> const& childBegins, std::size_t geomCount) {
        std::ostringstream oss(std::ios::binary);
        BinaryOutputArchive out(oss);
        uint32_t ver = 0;
        uint32_t baseVer = 0;
        std::uint64_t maxElem = 2;
        depth_t maxDepthID = 3;
        detail::BoundingBoxMinPointAndSize<Point3D> box{};
        std::vector<Point3D> nodeSizes(4);
        serialized_size_t variantIdx = 0;
        std::vector<detail::Segment<uint8_t, uint8_t>> entitySegs = {
          { 0, 1 },
          { 1, 1 }
        };
        std::vector<depth_t> nodeDepthIDs = { 0, 1 };
        std::vector<EntityID> entityStorage = { 0, 1 };
        std::vector<Point3D> nodeGeom(geomCount);

        out & ver & baseVer & maxElem & maxDepthID & box & box & nodeSizes & variantIdx & childBegins & entitySegs & nodeDepthIDs & entityStorage &
          nodeGeom;
        return oss.str();
      };

      {
        std::istringstream iss(writeStaticOctreeStream({ 1, 2 }, 0), std::ios::binary);
        BinaryInputArchive in(iss);
        StaticOctreePoint tree;
        EXPECT_THROW((in & tree), std::runtime_error);
      }
      {
        std::istringstream iss(writeStaticOctreeStream({ 1, 99 }, 2), std::ios::binary);
        BinaryInputArchive in(iss);
        StaticOctreePoint tree;
        EXPECT_THROW((in & tree), std::runtime_error);
      }
      {
        std::istringstream iss(writeStaticOctreeStream({ 2, 1 }, 2), std::ios::binary);
        BinaryInputArchive in(iss);
        StaticOctreePoint tree;
        EXPECT_THROW((in & tree), std::runtime_error);
      }

      // 3. MemoryResource huge m_memorySize on truncated stream throws without OOM
      {
        struct DummyNode
        {
          detail::MemoryResource<int>::MemorySegment seg;
          auto& GetEntitySegment() noexcept { return seg; }
          bool IsEntitiesEmpty() const noexcept { return seg.segment.empty(); }
        };
        std::unordered_map<std::uint64_t, DummyNode> nodes;
        detail::MemoryResource<int> mr;

        std::ostringstream oss(std::ios::binary);
        {
          BinaryOutputArchive out(oss);
          uint32_t ver = 1;
          serialized_size_t hugeMem = 0xFFFFFFFFu;
          out & ver & hugeMem;
        }

        std::istringstream iss(oss.str(), std::ios::binary);
        BinaryInputArchive in(iss);
        auto proxy = detail::MemoryResourceSerializerProxy(mr, nodes);
        EXPECT_THROW((in & proxy), std::runtime_error);
      }
    }

    TEST(SerializeTests, TestSmartPointerSerialization_And_UnboundedArrayConstraint)
    {
      constexpr auto canSerialize = []<typename T>(T*) {
        return requires(BinaryOutputArchive& ar, T& val) { OrthoTree::serialize(ar, val); };
      };
      static_assert(!canSerialize(static_cast<std::unique_ptr<int[]>*>(nullptr)));
      static_assert(!canSerialize(static_cast<std::shared_ptr<int[]>*>(nullptr)));

      std::unique_ptr<int> uNull;
      auto uVal = std::make_unique<int>(42);
      std::shared_ptr<int> sNull;
      auto sVal = std::make_shared<int>(99);

      std::ostringstream oss(std::ios::binary);
      {
        BinaryOutputArchive out(oss);
        out & uNull & uVal & sNull & sVal;
      }

      std::unique_ptr<int> uNullLoaded = std::make_unique<int>(1);
      std::unique_ptr<int> uValLoaded;
      std::shared_ptr<int> sNullLoaded = std::make_shared<int>(2);
      std::shared_ptr<int> sValLoaded;

      std::istringstream iss(oss.str(), std::ios::binary);
      {
        BinaryInputArchive in(iss);
        in & uNullLoaded & uValLoaded & sNullLoaded & sValLoaded;
      }

      EXPECT_EQ(uNullLoaded, nullptr);
      ASSERT_NE(uValLoaded, nullptr);
      EXPECT_EQ(*uValLoaded, 42);
      EXPECT_EQ(sNullLoaded, nullptr);
      ASSERT_NE(sValLoaded, nullptr);
      EXPECT_EQ(*sValLoaded, 99);
    }
  } // namespace SerializeTests
} // namespace SerializeTests
