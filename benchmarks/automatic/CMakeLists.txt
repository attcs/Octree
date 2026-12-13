# Google Benchmark based benchmarks. Builds standalone or from the root with ORTHOTREE_BUILD_BENCHMARKS=ON.
cmake_minimum_required(VERSION 3.14)
project(OrthoTreeBenchmarks LANGUAGES CXX)

if(NOT TARGET OrthoTree::OrthoTree)
  add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../.. orthotree)
endif()
include(${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/OrthoTreeDependencies.cmake)

# main.cpp includes the submodule's header directly
if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/external/benchmark/CMakeLists.txt)
  message(FATAL_ERROR "OrthoTree: Google Benchmark submodule is missing, run: git submodule update --init")
endif()

if(NOT TARGET benchmark::benchmark)
  set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
  set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
  set(BENCHMARK_ENABLE_WERROR OFF CACHE BOOL "" FORCE)
  set(BENCHMARK_INSTALL_DOCS OFF CACHE BOOL "" FORCE)
  add_subdirectory(external/benchmark EXCLUDE_FROM_ALL)
endif()

add_executable(orthotree_benchmarks main.cpp)
target_link_libraries(orthotree_benchmarks PRIVATE OrthoTree::OrthoTree benchmark::benchmark)
orthotree_set_benchmark_options(orthotree_benchmarks)
