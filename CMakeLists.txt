cmake_minimum_required(VERSION 3.21)
project(ctopo VERSION 1.0.0 LANGUAGES CXX)

# INTERFACE library definition
add_library(ctopo INTERFACE)
add_library(ctopo::ctopo ALIAS ctopo)

# C++20 requirement
target_compile_features(ctopo INTERFACE cxx_std_20)

# Include directories with generator expressions (per D-05)
target_include_directories(ctopo INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

# OCCT optional integration (OCCT-03) — ASSUMED: package name is OpenCASCADE
# If this fails, OCCT adapter compiles as empty stub per D-06
find_package(OpenCASCADE QUIET)
if(OpenCASCADE_FOUND)
  target_compile_definitions(ctopo INTERFACE CTOPO_HAS_OCCT=1)
  message(STATUS "OpenCASCADE found: OCCT adapter enabled")
else()
  message(STATUS "OpenCASCADE not found: OCCT adapter disabled (empty stub)")
endif()

# Install/export targets for find_package() consumers
include(CMakePackageConfigHelpers)

# Generate cmake/ctopoConfig.cmake in build directory
configure_package_config_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/ctopoConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/cmake/ctopoConfig.cmake
  INSTALL_DESTINATION lib/cmake/ctopo
)

# Generate version file
write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/cmake/ctopoConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY AnyNewerVersion
)

# Install library target
install(TARGETS ctopo EXPORT ctopoTargets)

# Install exported target file
install(EXPORT ctopoTargets
  FILE ctopoTargets.cmake
  NAMESPACE ctopo::
  DESTINATION lib/cmake/ctopo
)

# Install generated cmake files
install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/cmake/ctopoConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/cmake/ctopoConfigVersion.cmake
  DESTINATION lib/cmake/ctopo
)

# Build-tree export for add_subdirectory() consumers
# Export build-tree targets for use when added as subdirectory
export(EXPORT ctopoTargets
  FILE ${CMAKE_CURRENT_BINARY_DIR}/cmake/ctopoTargets.cmake
  NAMESPACE ctopo::
)

# Engine submodule
add_subdirectory(src/engine)

# Test infrastructure
enable_testing()
add_subdirectory(tests)
