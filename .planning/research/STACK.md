# Stack Research

**Domain:** C++20 Header-Only TDA Library
**Researched:** 2026-04-12
**Confidence:** MEDIUM

## Recommended Stack

### Core Technologies

| Technology | Version | Purpose | Why Recommended |
|------------|---------|---------|----------------|
| CMake | 3.21+ | Build system | Industry standard for C++; FetchContent available since 3.14, header-only INTERFACE library pattern mature |
| C++20 | ISO/IEC 14882:2020 | Language | Concepts, ranges, coroutines, jthread with stop_token enable modern zero-overhead abstractions |
| std::pmr | C++17/20 | Memory allocation | Polymorphic_allocator and memory_resource provide runtime-flexible allocation without external dependencies |
| std::jthread + atomics | C++20 | Parallelism | Cooperative cancellation via stop_token, atomic wait/notify; no external library needed |
| std::ranges | C++20 | Algorithm API | Composable, lazy evaluation; ideal for TDA's filter-then-map-reduce patterns |

### Supporting Libraries

| Library | Version | Purpose | When to Use |
|---------|---------|---------|-------------|
| None (zero dependencies) | - | Philosophy | MIT header-only delivery; integration burden zero |
| std::unordered_map | C++11 | Default hash map | Single-threaded TDA; no external deps |
| robin-hood-hashing (optional) | latest | Memory optimization | Only if profiling shows hash collision overhead; via FetchContent only |
| Google SparseHash (optional) | latest | Memory optimization | Only for extreme memory constraints; via FetchContent only |

### Development Tools

| Tool | Purpose | Notes |
|------|---------|-------|
| CMake 3.21+ | Build/config | Use `FetchContent_MakeAvailable()` for dependencies |
| CMake INTERFACE library | Header-only packaging | `add_library(ctopo INTERFACE)` with generator expressions |
| CMake PRESET | Reproducible builds | `cmake --preset` for developers; `-DCMAKE_BUILD_TYPE=Release` |
| CMake Export/Install | Distribution | Generate Config.cmake for `find_package()` consumption |

## Installation

### Header-Only Integration (No Build)

```cmake
# Consumer's CMakeLists.txt - zero build burden
find_package(ctopo REQUIRED)
target_link_libraries(my_target PRIVATE ctopo::ctopo)
```

### Development with Dependencies

```cmake
# For optional dependencies (only if needed)
include(FetchContent)
FetchContent_Declare(
  robin_hood_hashing
  GIT_REPOSITORY https://github.com/martinus/robin-hood-hashing.git
  GIT_TAG <version>
)
FetchContent_MakeAvailable(robin_hood_hashing)
```

### Build and Install (For Plugin Distribution)

```cmake
# In ctopo's CMakeLists.txt
add_library(ctopo INTERFACE)
target_include_directories(ctopo INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
install(TARGETS ctopo EXPORT ctopoTargets)
install(EXPORT ctopoTargets FILE ctopoTargets.cmake NAMESPACE ctopo:: DESTINATION lib/cmake/ctopo)
```

## Alternatives Considered

| Recommended | Alternative | When to Use Alternative |
|-------------|-------------|-------------------------|
| CMake INTERFACE | Bazel/Blaze | Only if integration ecosystem demands it; CMake has superior CAx kernel support |
| std::pmr | TBB (Threading Building Blocks) | TBB if complex parallel patterns (reductions, pipelines) needed; adds Intel dependency |
| std::jthread | std::async + future | std::async lacks cancellation control; jthread's stop_token is superior for long-running TDA computations |
| std::unordered_map | absl::flat_hash_map | Google Abseil if already in ecosystem; adds dependency for marginal hash performance |
| No external memory pool | Boost.Pool | Boost adds significant weight; std::pmr::synchronized_pool_resource covers most cases |

## What NOT to Use

| Avoid | Why | Use Instead |
|-------|-----|-------------|
| Boost | Massive dependency; contradicts header-only zero-burden goal | std::pmr with custom memory_resource |
| OpenMP | Compiler-specific pragmas; awkward with runtime algorithm selection | std::jthread + std::atomic |
| std::thread (raw) | No cooperative cancellation; requires manual join/detach | std::jthread with stop_token |
| MPI | Distributed computing; out of scope per PROJECT.md | std::jthread for单机 parallelism |
| GUDHI as dependency | Not header-only; complex build; overkill | Reference GUDHI algorithms, implement leaner version |
| Pre-C++20 allocators | Lacks std::pmr polymorphic flexibility | std::pmr::polymorphic_allocator |

## Stack Patterns by Variant

**If zero-dependency absolute (integration priority highest):**
- Use only C++20 standard library
- CMake INTERFACE library with no FetchContent
- std::pmr::new_delete_resource for all allocations
- Single-threaded initial release; std::jthread for future parallelism

**If memory-constrained environments (large point clouds):**
- Use std::pmr::synchronized_pool_resource for small object pooling
- Use std::pmr::monotonic_buffer_resource for filtration construction
- Implement custom memory_resource for TDA-specific allocation patterns

**If parallelism required (multi-core optimization):**
- Use std::jthread with stop_token for cancellable parallel loops
- Use std::atomic for lock-free reduced boundary matrix operations
- Use std::latch/barrier for phase synchronization
- Defer TBB evaluation until profiling proves std::jthread insufficient

## Version Compatibility

| Component | Compatible With | Notes |
|-----------|-----------------|-------|
| CMake | 3.14+ (FetchContent), 3.21+ (PRESET) | 3.14 minimum for FetchContent, 3.21 for modern presets |
| C++20 | GCC 10+, Clang 10+, MSVC 2019 16.6+ | Verify compiler support; some TDA code may need 11+ |
| std::pmr | C++17 | Widely supported; no concerns |
| std::jthread | C++20 | Requires C++20; ensure integration environment supports |

## Technical Debt Notes

1. **Ripser Compatibility**: Ripser uses C++11 and `std::unordered_map`. For integration, wrap Ripser's algorithm in a C++20 concepts-constrained interface rather than modifying Ripser itself.

2. **GUDHI Reference**: GUDHI uses CMake 3.15+ with submodules. If referencing GUDHI algorithms, note their code is not header-only and uses CGAL/Eigen dependencies.

3. **ABI Stability**: Header-only with inline definitions causes ODR issues. Use explicit template instantiation where possible, or ensure identical compilation flags across plugin boundaries.

## Sources

- [CMake FetchContent Documentation](https://cmake.org/cmake/help/latest/module/FetchContent.html) -- HIGH
- [CMake Importing/Exporting Guide](https://cmake.org/cmake/help/latest/guide/importing-exporting/index.html) -- HIGH
- [cppreference: C++ thread](https://en.cppreference.com/w/cpp/thread) -- HIGH
- [cppreference: C++ memory](https://en.cppreference.com/w/cpp/memory) -- HIGH
- [Ripser GitHub](https://github.com/Ripser/ripser) -- MEDIUM (verified C++11, header-only, Makefile)
- [GUDHI GitHub](https://github.com/GUDHI/gudhi-devel) -- MEDIUM (verified CMake, modular, not header-only)
- [DIPHA GitHub](https://github.com/DIPHA/dipha) -- MEDIUM (verified CMake, not header-only)

---
*Stack research for: C++20 Header-Only TDA Library*
*Researched: 2026-04-12*
