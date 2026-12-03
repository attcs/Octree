# Adapter tests for Boost.Geometry, CGAL, Eigen, glm, Unreal, UNIGINE and XYZ types.

orthotree_require_gtest()
orthotree_require_boost()
orthotree_require_cgal()
orthotree_require_eigen()
orthotree_require_glm()

set(missing_dependencies)
foreach(dependency_target GTest::gtest_main Boost::headers CGAL::CGAL Eigen3::Eigen glm::glm)
  if(NOT TARGET ${dependency_target})
    list(APPEND missing_dependencies ${dependency_target})
  endif()
endforeach()

if(missing_dependencies)
  message(WARNING "OrthoTree: adapter tests are skipped, missing: ${missing_dependencies}")
  return()
endif()

add_executable(orthotree_adaptortests test.cpp)
target_include_directories(orthotree_adaptortests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orthotree_adaptortests PRIVATE
  OrthoTree::OrthoTree GTest::gtest_main Boost::headers CGAL::CGAL Eigen3::Eigen glm::glm
)
orthotree_set_test_options(orthotree_adaptortests)

include(GoogleTest)
gtest_discover_tests(orthotree_adaptortests DISCOVERY_MODE PRE_TEST)
