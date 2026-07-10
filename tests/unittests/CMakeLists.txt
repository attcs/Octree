# Unit tests using GoogleTest.

orthotree_require_gtest()
orthotree_require_boost()
orthotree_require_eigen()

if(NOT TARGET GTest::gtest_main)
  message(WARNING "OrthoTree: GoogleTest not found, unit tests are skipped.")
  return()
endif()

add_executable(orthotree_unittests
  bitset.arithmetic.tests.cpp
  bvh.tests.cpp
  collision.tests.cpp
  compile.tests.cpp
  example.tests.cpp
  general.tests.cpp
  knn.tests.cpp
  longint.tests.cpp
  mr.tests.cpp
  performance.tests.cpp
  random.tests.cpp
  search.tests.cpp
  serialize.tests.cpp
  single_header.tests.cpp
  tree_core.tests.cpp
)

if(TARGET Boost::headers AND TARGET Eigen3::Eigen)
  target_sources(orthotree_unittests PRIVATE adapter.tests.cpp)
  target_link_libraries(orthotree_unittests PRIVATE Boost::headers Eigen3::Eigen)
else()
  message(WARNING "OrthoTree: Boost or Eigen not found, adapter.tests.cpp is skipped.")
endif()

target_include_directories(orthotree_unittests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orthotree_unittests PRIVATE OrthoTree::OrthoTree GTest::gtest_main)
orthotree_set_test_options(orthotree_unittests)

include(GoogleTest)
gtest_discover_tests(orthotree_unittests DISCOVERY_MODE PRE_TEST)
