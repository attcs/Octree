# Hand-written benchmarks writing report.csv. Builds standalone or from the root with ORTHOTREE_BUILD_BENCHMARKS=ON.
cmake_minimum_required(VERSION 3.14)
project(OrthoTreeManualBenchmarks LANGUAGES CXX)

if(NOT TARGET OrthoTree::OrthoTree)
  add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../.. orthotree)
endif()
include(${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/OrthoTreeDependencies.cmake)

add_executable(orthotree_benchmarks_manual benchmarks.cpp)
target_link_libraries(orthotree_benchmarks_manual PRIVATE OrthoTree::OrthoTree)
orthotree_set_benchmark_options(orthotree_benchmarks_manual)
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND ORTHOTREE_BENCHMARK_NATIVE_OPTIMIZATIONS)
  target_compile_options(orthotree_benchmarks_manual PRIVATE -ffast-math)
endif()
