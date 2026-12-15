cmake_minimum_required(VERSION 3.14)

project(OrthoTree VERSION 3.4.0 LANGUAGES CXX)

# --- CPM.cmake (Optional but provided for convenience) ---
# If you want to use CPM to manage dependencies for tests or benchmarks
# include(cmake/CPM.cmake)

# --- Library Target ---
add_library(OrthoTree INTERFACE)
add_library(OrthoTree::OrthoTree ALIAS OrthoTree)

# C++20 requirement as per README
target_compile_features(OrthoTree INTERFACE cxx_std_20)

# Path to the headers
target_include_directories(OrthoTree INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

# --- Installation ---
include(GNUInstallDirs)

# Install the headers
install(DIRECTORY include/orthotree DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

# Create and install the export set
install(TARGETS OrthoTree 
    EXPORT OrthoTreeTargets
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(EXPORT OrthoTreeTargets
    FILE OrthoTreeTargets.cmake
    NAMESPACE OrthoTree::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/OrthoTree
)

# Configure package config files for find_package()
include(CMakePackageConfigHelpers)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/OrthoTreeConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/OrthoTreeConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/OrthoTreeConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/OrthoTree
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/OrthoTreeConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/OrthoTreeConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/OrthoTree
)

# --- Optional: Single Header Generation ---
find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_custom_target(generate_single_header
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/scripts/amalgamate.py
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Generating single header orthotree.h..."
    )
endif()

# --- Optional: Tests and Benchmarks (top-level project only) ---
if(CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
    option(ORTHOTREE_BUILD_TESTS "Build unit and adapter tests" OFF)
    option(ORTHOTREE_BUILD_BENCHMARKS "Build benchmarks" OFF)

    if(ORTHOTREE_BUILD_TESTS OR ORTHOTREE_BUILD_BENCHMARKS)
        include(cmake/OrthoTreeDependencies.cmake)
    endif()

    if(ORTHOTREE_BUILD_TESTS)
        # gtest_discover_tests(... DISCOVERY_MODE PRE_TEST)
        if(CMAKE_VERSION VERSION_LESS 3.18)
            message(FATAL_ERROR "OrthoTree: tests require CMake 3.18 or newer")
        endif()
        enable_testing()
        add_subdirectory(tests/unittests)
        add_subdirectory(tests/adaptortests)
    endif()

    if(ORTHOTREE_BUILD_BENCHMARKS)
        add_subdirectory(benchmarks/automatic)
        add_subdirectory(benchmarks/manual)
    endif()
endif()
