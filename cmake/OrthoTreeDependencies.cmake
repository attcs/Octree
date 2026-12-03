# Dependencies of the tests and benchmarks.
# Installed packages are used first (find_package(), e.g. vcpkg or Homebrew).
# Missing small ones (GoogleTest, Eigen, glm) are downloaded with CPM.cmake when ORTHOTREE_FETCH_DEPENDENCIES is ON.
# Boost and CGAL must be installed externally.

option(ORTHOTREE_FETCH_DEPENDENCIES "Download missing small test dependencies with CPM.cmake" ON)

# Only the tests need downloadable dependencies
if(ORTHOTREE_FETCH_DEPENDENCIES AND ORTHOTREE_BUILD_TESTS AND NOT COMMAND CPMFindPackage)
  include(${CMAKE_CURRENT_LIST_DIR}/CPM.cmake)
endif()

# Header-only download: expose the sources as an imported INTERFACE target
function(orthotree_add_header_only_target target include_dir)
  add_library(${target} INTERFACE IMPORTED GLOBAL)
  target_include_directories(${target} SYSTEM INTERFACE "${include_dir}")
endfunction()

function(orthotree_require_gtest)
  if(TARGET GTest::gtest_main)
    return()
  endif()

  if(NOT COMMAND CPMFindPackage)
    find_package(GTest CONFIG QUIET)
    return()
  endif()

  CPMFindPackage(
    NAME GTest
    VERSION 1.15.2
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
    FIND_PACKAGE_ARGUMENTS CONFIG
    OPTIONS "BUILD_GMOCK OFF" "INSTALL_GTEST OFF" "gtest_force_shared_crt ON"
  )
endfunction()

function(orthotree_require_eigen)
  if(TARGET Eigen3::Eigen)
    return()
  endif()

  if(NOT COMMAND CPMFindPackage)
    find_package(Eigen3 3.3 CONFIG QUIET)
    return()
  endif()

  CPMFindPackage(
    NAME Eigen3
    VERSION 3.4.0
    URL https://gitlab.com/libeigen/eigen/-/archive/3.4.0/eigen-3.4.0.tar.gz
    FIND_PACKAGE_ARGUMENTS CONFIG
    DOWNLOAD_ONLY YES
  )
  if(Eigen3_ADDED)
    orthotree_add_header_only_target(Eigen3::Eigen "${Eigen3_SOURCE_DIR}")
  endif()
endfunction()

function(orthotree_require_glm)
  if(TARGET glm::glm)
    return()
  endif()

  if(NOT COMMAND CPMFindPackage)
    find_package(glm CONFIG QUIET)
    return()
  endif()

  CPMFindPackage(
    NAME glm
    VERSION 1.0.1
    URL https://github.com/g-truc/glm/archive/refs/tags/1.0.1.tar.gz
    FIND_PACKAGE_ARGUMENTS CONFIG
    DOWNLOAD_ONLY YES
  )
  if(glm_ADDED)
    orthotree_add_header_only_target(glm::glm "${glm_SOURCE_DIR}")
  endif()
endfunction()

function(orthotree_require_boost)
  if(NOT TARGET Boost::headers)
    find_package(Boost CONFIG QUIET)
  endif()
endfunction()

function(orthotree_require_cgal)
  if(NOT TARGET CGAL::CGAL)
    find_package(CGAL CONFIG QUIET)
  endif()
endfunction()

# std::execution needs TBB with libstdc++; linked when available
function(orthotree_link_tbb target)
  if(NOT TARGET TBB::tbb)
    find_package(TBB CONFIG QUIET)
  endif()
  if(TARGET TBB::tbb)
    target_link_libraries(${target} PRIVATE TBB::tbb)
  endif()
endfunction()

function(orthotree_set_test_options target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /bigobj /permissive- /Zc:__cplusplus)
  endif()
  orthotree_link_tbb(${target})
endfunction()

option(ORTHOTREE_BENCHMARK_NATIVE_OPTIMIZATIONS "Optimize benchmarks for the host CPU (-O3 -march=native, AVX2)" ON)

function(orthotree_set_benchmark_options target)
  orthotree_link_tbb(${target})
  if(MSVC)
    target_compile_options(${target} PRIVATE /bigobj /permissive- /Zc:__cplusplus)
  endif()
  if(NOT ORTHOTREE_BENCHMARK_NATIVE_OPTIMIZATIONS)
    return()
  endif()

  set(is_x64 OFF)
  if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    set(is_x64 ON)
  endif()

  if(MSVC)
    target_compile_options(${target} PRIVATE $<$<NOT:$<CONFIG:Debug>>:/O2>)
    if(is_x64)
      target_compile_options(${target} PRIVATE /arch:AVX2)
    endif()
  else()
    include(CheckCXXCompilerFlag)
    check_cxx_compiler_flag(-march=native ORTHOTREE_HAS_MARCH_NATIVE)
    target_compile_options(${target} PRIVATE -O3 $<$<BOOL:${ORTHOTREE_HAS_MARCH_NATIVE}>:-march=native>)
    if(is_x64)
      target_compile_options(${target} PRIVATE -mavx2)
    endif()
  endif()
endfunction()
