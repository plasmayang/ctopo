cmake_minimum_required(VERSION 3.21)

# Test project — links against ctopo
project(ctopo_test CXX)

# Require C++20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# FetchContent for Catch2 (header-only testing)
include(FetchContent)
FetchContent_Declare(
  catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG v3.4.0
)
FetchContent_MakeAvailable(catch2)
include(${catch2_SOURCE_DIR}/extras/Catch.cmake)

# Create a helper header that aggregates all ctopo includes for tests
# This is tests/ctopo_test_helpers.hpp — created in next task

# Test executables
add_executable(test_concepts test_concepts.cpp)
target_link_libraries(test_concepts PRIVATE Catch2::Catch2WithMain ctopo::ctopo)
target_include_directories(test_concepts PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)

add_executable(test_handles test_handles.cpp)
target_link_libraries(test_handles PRIVATE Catch2::Catch2WithMain ctopo::ctopo)
target_include_directories(test_handles PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)

add_executable(test_memory test_memory.cpp)
target_link_libraries(test_memory PRIVATE Catch2::Catch2WithMain ctopo::ctopo)
target_include_directories(test_memory PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)

add_executable(test_simplex_tree test_simplex_tree.cpp)
target_link_libraries(test_simplex_tree PRIVATE Catch2::Catch2WithMain ctopo::ctopo)
target_include_directories(test_simplex_tree PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)

add_executable(test_boundary_matrix test_boundary_matrix.cpp)
target_link_libraries(test_boundary_matrix PRIVATE Catch2::Catch2WithMain ctopo::ctopo)
target_include_directories(test_boundary_matrix PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)

# Register tests with CTest
include(CTest)
catch_discover_tests(test_concepts)
catch_discover_tests(test_handles)
catch_discover_tests(test_memory)
catch_discover_tests(test_simplex_tree)
catch_discover_tests(test_boundary_matrix)

add_executable(test_vietoris_rips test_vietoris_rips.cpp)
target_link_libraries(test_vietoris_rips PRIVATE Catch2::Catch2WithMain ctopo::ctopo)
target_include_directories(test_vietoris_rips PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
catch_discover_tests(test_vietoris_rips)

add_executable(test_lower_star test_lower_star.cpp)
target_link_libraries(test_lower_star PRIVATE Catch2::Catch2WithMain ctopo::ctopo)
target_include_directories(test_lower_star PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
catch_discover_tests(test_lower_star)

add_executable(test_ph_ripser test_ph_ripser.cpp)
target_link_libraries(test_ph_ripser PRIVATE Catch2::Catch2WithMain ctopo::ctopo)
target_include_directories(test_ph_ripser PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
catch_discover_tests(test_ph_ripser)

add_executable(test_persistence_diagram test_persistence_diagram.cpp)
target_link_libraries(test_persistence_diagram PRIVATE Catch2::Catch2WithMain ctopo::ctopo)
target_include_directories(test_persistence_diagram PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
catch_discover_tests(test_persistence_diagram)

add_executable(test_ripser_validation test_ripser_validation.cpp)
target_link_libraries(test_ripser_validation PRIVATE Catch2::Catch2WithMain ctopo::ctopo)
target_include_directories(test_ripser_validation PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
catch_discover_tests(test_ripser_validation)