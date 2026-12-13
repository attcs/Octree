# Dependencies of the tests and benchmarks.
# Installed packages are used first (find_package(), e.g. vcpkg or Homebrew).
# Missing small ones (GoogleTest, Eigen, glm) are downloaded with CPM.cmake when ORTHOTREE_FETCH_DEPENDENCIES is ON.
# Boost and CGAL must be installed externally.

option(ORTHOTREE_FETCH_DEPENDENCIES "Download missing small test dependencies with CPM.cmake" ON)

# Only the tests need downloadable dependencies
if(ORTHOTREE_FETCH_DEPENDENCIES AND ORTHOTREE_BUILD_TESTS AND NOT COMMAND CPMAddPackage)
  include(${CMAKE_CURRENT_LIST_DIR}/CPM.cmake)
endif()

# Header-only download: expose the sources as an imported INTERFACE target
function(orthotree_add_header_only_target target include_dir)
  add_library(${target} INTERFACE IMPORTED GLOBAL)
  target_include_directories(${target} SYSTEM INTERFACE "${include_dir}")
endfunction()

# Installed packages are searched without a version and in both CONFIG and MODULE mode,
# so distro packages (and Find-modules) are accepted; the pinned release is downloaded only as a fallback.

function(orthotree_require_gtest)
  if(NOT TARGET GTest::gtest_main)
    find_package(GTest QUIET)
  endif()
  if(TARGET GTest::gtest_main OR NOT COMMAND CPMAddPackage)
    return()
  endif()

  CPMAddPackage(
    NAME GTest
    VERSION 1.15.2
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
    URL_HASH SHA256=7b42b4d6ed48810c5362c265a17faebe90dc2373c885e5216439d37927f02926
    OPTIONS "BUILD_GMOCK OFF" "INSTALL_GTEST OFF" "gtest_force_shared_crt ON"
  )
endfunction()

function(orthotree_require_eigen)
  if(NOT TARGET Eigen3::Eigen)
    find_package(Eigen3 QUIET)
  endif()
  if(TARGET Eigen3::Eigen OR NOT COMMAND CPMAddPackage)
    return()
  endif()

  CPMAddPackage(
    NAME Eigen3
    VERSION 3.4.0
    URL https://gitlab.com/libeigen/eigen/-/archive/3.4.0/eigen-3.4.0.tar.gz
    URL_HASH SHA256=8586084f71f9bde545ee7fa6d00288b264a2b7ac3607b974e54d13e7162c1c72
    DOWNLOAD_ONLY YES
  )
  if(Eigen3_ADDED)
    orthotree_add_header_only_target(Eigen3::Eigen "${Eigen3_SOURCE_DIR}")
  endif()
endfunction()

function(orthotree_require_glm)
  if(NOT TARGET glm::glm)
    find_package(glm QUIET)
  endif()
  if(TARGET glm::glm OR NOT COMMAND CPMAddPackage)
    return()
  endif()

  CPMAddPackage(
    NAME glm
    VERSION 1.0.1
    URL https://github.com/g-truc/glm/archive/refs/tags/1.0.1.tar.gz
    URL_HASH SHA256=9f3174561fd26904b23f0db5e560971cbf9b3cbda0b280f04d5c379d03bf234c
    DOWNLOAD_ONLY YES
  )
  if(glm_ADDED)
    orthotree_add_header_only_target(glm::glm "${glm_SOURCE_DIR}")
  endif()
endfunction()

function(orthotree_require_boost)
  if(NOT TARGET Boost::headers)
    find_package(Boost QUIET)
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
    find_package(TBB QUIET)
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

option(ORTHOTREE_BENCHMARK_NATIVE_OPTIMIZATIONS "Optimize benchmarks for the host CPU (-O3 -march=native; /O2 /arch:AVX2 with MSVC)" ON)

function(orthotree_set_benchmark_options target)
  orthotree_link_tbb(${target})
  if(MSVC)
    target_compile_options(${target} PRIVATE /bigobj /permissive- /Zc:__cplusplus)
  endif()
  if(NOT ORTHOTREE_BENCHMARK_NATIVE_OPTIMIZATIONS)
    return()
  endif()

  if(MSVC)
    target_compile_options(${target} PRIVATE $<$<NOT:$<CONFIG:Debug>>:/O2>)
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
      target_compile_options(${target} PRIVATE /arch:AVX2)
    endif()
  else()
    # -march=native enables AVX2 only where the host CPU supports it
    include(CheckCXXCompilerFlag)
    check_cxx_compiler_flag(-march=native ORTHOTREE_HAS_MARCH_NATIVE)
    target_compile_options(${target} PRIVATE $<$<NOT:$<CONFIG:Debug>>:-O3>)
    if(ORTHOTREE_HAS_MARCH_NATIVE)
      target_compile_options(${target} PRIVATE -march=native)
    endif()
  endif()
endfunction()
