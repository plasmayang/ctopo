# CMake configuration for the Algebraic Topology Framework (Engine Submodule)
cmake_minimum_required(VERSION 3.10)

# --- Find Dependencies ---
find_package(Eigen3 QUIET)
if(NOT Eigen3_FOUND)
    add_library(Eigen3::Eigen INTERFACE IMPORTED)
    set_target_properties(Eigen3::Eigen PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/../eigen"
    )
endif()

find_package(GTest QUIET)
if(NOT GTest_FOUND)
    include(FetchContent)
    FetchContent_Declare(
      googletest
      GIT_REPOSITORY https://github.com/google/googletest.git
      GIT_TAG        release-1.12.1
    )
    # For Windows: Prevent overriding the parent project's compiler/linker settings
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    add_library(GTest::Main ALIAS gtest_main)
endif()

# --- Library Target ---
# 'ctopo_engine' is a static library containing the core logic.
add_library(ctopo_engine STATIC
    src/atopo.cpp
    src/atopo_solver.cpp
)
target_compile_features(ctopo_engine PUBLIC cxx_std_20)

# Public includes are needed by any code that uses the atopo library.
target_include_directories(ctopo_engine PUBLIC
    inc
)

# Link atopo against its dependencies.
target_link_libraries(ctopo_engine
    PUBLIC
        Eigen3::Eigen
)

# --- Testing Setup ---
add_executable(math_cc_tests
    ../../tests/math_cc_tests/test_unit_math.cpp
    ../../tests/math_cc_tests/test_unit_concepts.cpp
    ../../tests/math_cc_tests/test_unit_operators.cpp
    ../../tests/math_cc_tests/test_integration_homology.cpp
    ../../tests/math_cc_tests/test_integration_persistence.cpp
)
target_compile_features(math_cc_tests PUBLIC cxx_std_20)

target_include_directories(math_cc_tests PRIVATE ../../tests/math_cc_tests)

target_link_libraries(math_cc_tests PRIVATE
    ctopo_engine
    GTest::Main
)

include(GoogleTest)
gtest_discover_tests(math_cc_tests)
