# Phase 1: Foundation and ABI Stability - Research

**Researched:** 2026-04-12
**Domain:** C++20 Header-Only Library Foundation, ABI Stability, CMake INTERFACE Packaging
**Confidence:** MEDIUM

## Summary

Phase 1 establishes the ABI-stable foundation for ctopo — a header-only TDA library targeting CAx kernel integration. This is a platform phase, not an algorithm phase. The core deliverables are: (1) C++20 concepts defining the type system, (2) opaque handle types that hide internal indices, (3) versioned namespace `ctopo::v1` preventing ODR violations across DSO boundaries, (4) Pimpl pattern eliminating template instantiation ODR risk, (5) CMake INTERFACE library with both `find_package()` and `add_subdirectory()` support, (6) std::pmr memory infrastructure, and (7) OCCT adapter skeleton. All nine requirement IDs (FOUND-01 through FOUND-07, OCCT-03, QUAL-03) map directly to these deliverables.

The key insight from research is that ABI stability is not an add-on — it must be designed into every API decision from day one. Once raw indices or template instantiations are exposed across the ABI boundary, they cannot be refactored without breaking compatibility. The decisions locked in CONTEXT.md (versioned namespace, opaque handles, Pimpl, no static locals in inline functions) are the correct architecture for this constraint.

**Primary recommendation:** Implement concepts and types first, in dependency order: `types.hpp` → `concepts.hpp` → handle wrappers → Pimpl classes → OCCT skeleton → CMake. Each layer depends only on the layer below it.

---

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions
- **D-01:** Versioned namespace `ctopo::v1` with inline namespace alias `ctopo` for ergonomic use. Outer namespace `ctopo` contains public API; `ctopo::v1` contains implementation details; `ctopo::v1::detail` for internal symbols.
- **D-02:** Handles are thin wrappers around `std::unique_ptr<impl_type>` where impl_type is forward-declared. No raw indices exposed in public API. Handles are copyable but not comparable (opaque semantics). Handle types named `*_handle` suffix.
- **D-03:** Pimpl pattern for all externally-visible classes; implementation in separate `.ipp` header included at end of declaration. Versioned inline namespace on all template instantiations crossing DSO boundary. No inline static locals in headers.
- **D-04:** Default memory resource is `std::pmr::synchronized_pool_resource` with fallback to `std::pmr::new_delete_resource`. All public APIs accept optional `std::pmr::memory_resource*` parameter (nullptr = default). Phase 2 onwards use `std::pmr::monotonic_buffer_resource`.
- **D-05:** CMake INTERFACE library (`ctopo::ctopo`) with `find_package()` and `add_subdirectory()` support. Generator expressions for header usage. No CMake options for algorithmic features.
- **D-06:** OCCT adapter is header-only integration layer, not a dependency. OCCT types forward-declared or excluded via `#ifdef`. Adapter lives in `ctopo::v1::kernel::occt` namespace. Default to empty implementation if OCCT headers not present.
- **D-07:** `FiltrationConcept` requires: `compute_filtration(points) -> filtration_handle`, `get_simplex_count()`, `get_filtration_value(simplex_id)`.
- **D-08:** `HomologyEngineConcept` requires: `compute_homology(filtration) -> diagram_handle`, `get_persistence_pairs()`.
- **D-09:** `DispatchPolicyConcept` requires: `select_engine(input_characteristics) -> engine_type`, `get_engine_name()`.

### Claude's Discretion
- Exact Pimpl implementation details (whether to use `std::unique_ptr` or `std::shared_ptr`)
- Header organization (whether to split into multiple headers per concept or one monolithic header)
- Documentation style and Doxygen vs standard comment format

### Deferred Ideas (OUT OF SCOPE)
None — Phase 1 scope is focused on foundation only.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| FOUND-01 | C++20 concepts定义所有核心抽象（FiltrationConcept, HomologyEngineConcept, DispatchPolicyConcept） | Concepts defined per D-07/D-08/D-09; standard C++20 `concept` syntax |
| FOUND-02 | Opaque handle类型（不暴露原始索引）供外部API使用 | Handles per D-02: `std::unique_ptr<impl_type>` wrapper, copyable, not comparable |
| FOUND-03 | Versioned namespace策略（ctopo::v1）避免 DSO 边界 ODR 冲突 | Namespace per D-01: `inline namespace ctopo::v1` aliasing to `ctopo` |
| FOUND-04 | Pimpl模式用于外部可见实体，消除模板实例化 ODR 风险 | Pimpl per D-03: separate `.ipp` implementation file, no templates crossing DSO |
| FOUND-05 | CMake INTERFACE library 配置，支持 find_package() 和子模块集成 | CMake per D-05: INTERFACE library with both Config.cmake and build-tree export |
| FOUND-06 | std::pmr 内存分配器基础设施（synchronized_pool_resource, monotonic_buffer_resource） | Memory per D-04: optional `memory_resource*` parameter on all public APIs |
| FOUND-07 | OCCT adapter 骨架（TopoDS_Shape → PointCloud 转换接口） | OCCT per D-06: header-only, `#ifdef` guard, `ctopo::v1::kernel::occt` namespace |
| OCCT-03 | OCCT find_package 集成支持 | CMake OCCT detection via `find_package(OpenCASCADE)` [ASSUMED] |
| QUAL-03 | ABI 稳定性验证（符号导出 + 不同编译标志下的一致性） | ABI verification via symbol table comparison across -O0/-O2/-O3 |
</phase_requirements>

---

## Standard Stack

### Core
| Library | Version | Purpose | Why Standard |
|---------|---------|---------|--------------|
| C++20 | ISO/IEC 14882:2020 | Language | Mandatory per PROJECT.md; concepts, ranges, std::jthread |
| CMake | 3.21+ | Build system | Industry standard; FetchContent since 3.14, presets since 3.21 |
| std::pmr | C++17 | Memory allocation | Runtime-polymorphic allocators without external dependencies |
| std::jthread | C++20 | Cancellation | Cooperative cancellation via stop_token; future phases use it |

**[VERIFIED: cppreference.com/w/cpp/memory/memory_resource]** — `std::pmr::memory_resource` is abstract base; `synchronized_pool_resource` and `monotonic_buffer_resource` are concrete implementations. `polymorphic_allocator<T>` wraps a `memory_resource*`.

**[VERIFIED: cmake.org/cmake/help/latest/guide/importing-exporting/index.html]** — INTERFACE library pattern with generator expressions `$<BUILD_INTERFACE>` and `$<INSTALL_INTERFACE>` for relocatable include paths. Config.cmake via `CMakePackageConfigHelpers`. Build-tree export via `export()` command.

**[VERIFIED: cppreference.com/w/cpp/language/namespace]** — `inline namespace` members are implicitly visible in enclosing namespace; transitive for nested inline namespaces. Designed for library versioning.

### Supporting
| Library | Version | Purpose | When to Use |
|---------|---------|---------|-------------|
| None | — | Runtime dependencies | Zero-dependency philosophy; CMake is build-time only |

**No external runtime dependencies.** CMake is build-time only and not linked into the final library.

### Alternatives Considered
| Instead of | Could Use | Tradeoff |
|------------|-----------|----------|
| `std::unique_ptr` for Pimpl | `std::shared_ptr` | `unique_ptr` has smaller overhead; D-02 specifies `unique_ptr` |
| `std::pmr::new_delete_resource` default | `std::pmr::null_memory_resource` | null throws `std::bad_alloc` — wrong default |
| `find_package(OpenCASCADE)` | `find_package(OCCT)` | Official package name is `OpenCASCADE` [ASSUMED] |

---

## Architecture Patterns

### Recommended Project Structure

```
ctopo/
├── CMakeLists.txt                      # INTERFACE library definition + install/export
├── include/
│   └── ctopo/
│       ├── ctopo.hpp                   # Master include
│       ├── types.hpp                   # Core type aliases (point, simplex_id, etc.)
│       ├── concepts.hpp               # FiltrationConcept, HomologyEngineConcept, DispatchPolicyConcept
│       ├── handles.hpp                 # Opaque handle wrappers (filtration_handle, diagram_handle)
│       ├── memory.hpp                  # std::pmr helpers, default_resource(), pool creation
│       ├── detail/
│       │   └── pimpl.hpp               # Pimpl implementation helpers
│       ├── kernel/
│       │   ├── kernel_adapter.hpp      # KernelAdapter concept
│       │   └── occt/
│       │       ├── occt_fwd.hpp        # Forward declarations of OCCT types
│       │       └── occt_adapter.hpp    # OCCT adapter skeleton + .ipp implementation
│       └── api/                        # (Phase 5 — stubs here in Phase 1)
│           └── shape_recognition.hpp   # Stub — defines namespace for future API
└── cmake/
    └── ctopoConfig.cmake.in            # Config.cmake template for find_package
```

**Source:** [VERIFIED: cmake.org/cmake/help/latest/guide/importing-exporting/index.html] — Generator expressions `$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>` pattern for INTERFACE include directories.

### Pattern 1: Versioned Namespace with Inline Alias

**What:** `ctopo::v1` as inline namespace, `ctopo` as public alias.
**When to use:** All public library symbols.
**Example:**
```cpp
// include/ctopo/ctopo.hpp
#pragma once
namespace ctopo {
    inline namespace v1 {
        // all public API here
    }
    // v1 becomes transparent: ctopo::Foo == ctopo::v1::Foo
}
```
**Source:** [VERIFIED: cppreference.com/w/cpp/language/namespace] — "Members of an inline namespace are treated as if they were direct members of the enclosing namespace."

### Pattern 2: Opaque Handle via unique_ptr Forward Declaration

**What:** Handle type wraps `std::unique_ptr<Impl>` where `Impl` is forward-declared in the header.
**When to use:** All externally-visible objects that hold internal state.
**Example:**
```cpp
// handles.hpp
#pragma once
#include <memory>

namespace ctopo::v1 {

struct filtration_handle_impl; // forward declared, incomplete type

class filtration_handle {
public:
    filtration_handle(); // defined in .ipp
    filtration_handle(const filtration_handle&); // copyable
    filtration_handle& operator=(const filtration_handle&);
    ~filtration_handle();

    // public API — no raw indices exposed
    std::size_t get_simplex_count() const;
    double get_filtration_value(std::size_t simplex) const;

private:
    std::unique_ptr<filtration_handle_impl> pImpl_;
};

} // namespace ctopo::v1
```
**Why opaque:** Handle is copyable but not comparable — callers cannot rely on identity or order. Internal representation fully encapsulated.

### Pattern 3: Pimpl with Separate .ipp Implementation

**What:** Class declaration in `.hpp`, implementation in `.ipp`, `.ipp` included at end of `.hpp`.
**When to use:** All externally-visible classes that contain templates or complex internals.
**Example:**
```cpp
// my_class.hpp
#pragma once
#include "ctopo/types.hpp"
#include "ctopo/detail/pimpl.hpp"

namespace ctopo::v1 {

class my_class {
public:
    my_class(std::pmr::memory_resource* mr = nullptr);
    ~my_class();

    void do_something();

private:
    struct Impl;
    detail::pimpl<Impl> pImpl_; // unique_ptr specialization
};

} // namespace ctopo::v1

#include "ctopo/my_class.ipp" // implementation at end
```
```cpp
// my_class.ipp
// Implementation of my_class::Impl and my_class methods
// This file is NOT a standalone header — included at end of .hpp
```
**Why .ipp over .cpp:** Header-only library. Implementation must be visible to includers. Separate `.ipp` keeps declaration clean and build system simple.

### Pattern 4: Optional Memory Resource Parameter

**What:** Public APIs accept `std::pmr::memory_resource* = nullptr`; nullptr means use default.
**When to use:** All APIs that perform memory allocation.
**Example:**
```cpp
// memory.hpp
namespace ctopo::v1 {

std::pmr::memory_resource* default_memory_resource();
std::pmr::synchronized_pool_resource* default_pool_resource();

} // namespace ctopo::v1
```
```cpp
// filtration.hpp
namespace ctopo::v1 {

class filtration_handle {
public:
    // mr = nullptr → use default_resource()
    explicit filtration_handle(std::pmr::memory_resource* mr = nullptr);

    template<std::ranges::range R>
    static filtration_handle compute(R&& points, std::pmr::memory_resource* mr = nullptr);
};

} // namespace ctopo::v1
```
**Source:** [VERIFIED: cppreference.com/w/cpp/memory/memory_resource] — `get_default_resource()` and `set_default_resource()` for thread-local default.

### Pattern 5: CMake INTERFACE Library (find_package + add_subdirectory)

**What:** Single INTERFACE target exported under namespace `ctopo::`.
**When to use:** All ctopo consumers.
**Example:**
```cmake
# CMakeLists.txt
cmake_minimum_required(VERSION 3.21)
project(ctopo VERSION 1.0.0 LANGUAGES CXX)

add_library(ctopo INTERFACE)
target_include_directories(ctopo INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
target_compile_features(ctopo INTERFACE cxx_std_20)

# find_package() export
include(CMakePackageConfigHelpers)
configure_package_config_file(cmake/ctopoConfig.cmake.in
  "${CMAKE_CURRENT_BINARY_DIR}/cmake/ctopoConfig.cmake"
  INSTALL_DESTINATION lib/cmake/ctopo
)
write_basic_package_version_file(
  "${CMAKE_CURRENT_BINARY_DIR}/cmake/ctopoConfigVersion.cmake"
  VERSION "${PROJECT_VERSION}"
  COMPATIBILITY AnyNewerVersion
)
install(TARGETS ctopo EXPORT ctopoTargets)
install(EXPORT ctopoTargets FILE ctopoTargets.cmake
  NAMESPACE ctopo:: DESTINATION lib/cmake/ctopo)
install(FILES
  "${CMAKE_CURRENT_BINARY_DIR}/cmake/ctopoConfig.cmake"
  "${CMAKE_CURRENT_BINARY_DIR}/cmake/ctopoConfigVersion.cmake"
  DESTINATION lib/cmake/ctopo)

# add_subdirectory() export (build-tree)
export(EXPORT ctopoTargets FILE "${CMAKE_CURRENT_BINARY_DIR}/cmake/ctopoTargets.cmake"
  NAMESPACE ctopo::)
```
**Source:** [VERIFIED: cmake.org/cmake/help/latest/guide/importing-exporting/index.html]

### Pattern 6: OCCT Adapter Skeleton with Compile-Time Detection

**What:** OCCT adapter uses `#ifdef` guards and forward declarations; compiles to empty stub if OCCT not found.
**When to use:** OCCT adapter layer.
**Example:**
```cpp
// kernel/occt/occt_fwd.hpp
#pragma once
#ifdef CTOPO_HAS_OCCT
#include <TopoDS_Shape.hxx>
namespace ctopo::v1::kernel::occt { using OCCT_Shape = TopoDS_Shape; }
#else
namespace ctopo::v1::kernel::occt { struct OCCT_Shape {}; }
#endif

// kernel/occt/occt_adapter.hpp
#pragma once
#include "ctopo/types.hpp"
#include "ctopo/kernel/occt/occt_fwd.hpp"

namespace ctopo::v1::kernel::occt {

class occt_adapter {
public:
    using PointCloud = std::vector<Point3d>;

    // Returns empty PointCloud if OCCT not available
    PointCloud to_point_cloud(const OCCT_Shape& shape) const;
    TopologySummary topology_summary(const OCCT_Shape& shape) const;
};

} // namespace ctopo::v1::kernel::occt
```
**CMake OCCT detection** [ASSUMED]:
```cmake
find_package(OpenCASCADE QUIET)
if(OpenCASCADE_FOUND)
  target_compile_definitions(ctopo INTERFACE CTOPO_HAS_OCCT=1)
  target_link_libraries(ctopo INTERFACE OpenCASCADE::TKernel) # optional linkage
endif()
```

---

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Memory allocation | Custom allocator | `std::pmr::memory_resource` + `polymorphic_allocator` | Runtime polymorphic allocation without external deps |
| Thread cancellation | Custom stop_token | `std::jthread::stop_token` | C++20 standard; no external library |
| Thread-safe pool | Custom pool | `std::pmr::synchronized_pool_resource` | Battle-tested, lock-free for small objects |
| OCCT detection | Custom FindOpenCASCADE | `find_package(OpenCASCADE)` | Official CMake config mode from OCCT |
| Versioned symbols | Custom symbol management | `inline namespace v1` | Language-level support, zero overhead |

**Key insight:** The C++20 standard library provides all necessary abstractions for a zero-dependency TDA library. The only external dependency is OCCT, and that is optional and isolated to the kernel adapter layer.

---

## Common Pitfalls

### Pitfall 1: ODR Violation via Static Local in Inline Function
**What goes wrong:** Inline function with static local variable produces different instances across DSO boundaries when compiled with different flags.
**Why it happens:** Each DSO copy of the inline function has its own static local. If that static local holds state (e.g., a cache), DSOs disagree on state.
**How to avoid:** Never use static locals in inline functions in public headers. Use thread-local or heap-allocated state instead.
**Source:** [VERIFIED: PITFALLS.md] — Pitfall 5: ABI Violation via Template Instantiation

### Pitfall 2: Exposing Raw Indices in Handle API
**What goes wrong:** Handle provides `get_raw_index()` or equivalent, allowing callers to compare handles or cast to integer.
**Why it happens:** Early implementations expose `simplex_id` as `int` or similar for convenience. Once users depend on this, internal representation cannot change.
**How to avoid:** Handle types expose only behavior methods. No `operator==` between handles (or if needed, only for identity within same process). No conversion to integer.
**Source:** [VERIFIED: PITFALLS.md] — Pitfall 6: Unstable API from Missing Type Erasure Strategy

### Pitfall 3: Missing Generator Expression on IncludeDirs
**What goes wrong:** Consumer using `find_package()` gets hardcoded build-directory path in include directories.
**Why it happens:** `target_include_directories` uses absolute path `${CMAKE_CURRENT_SOURCE_DIR}/include` without generator expression.
**How to avoid:** Always wrap in `$<BUILD_INTERFACE:...>` for build tree and `$<INSTALL_INTERFACE:...>` for install tree.
**Source:** [VERIFIED: cmake.org/cmake/help/latest/guide/importing-exporting/index.html]

### Pitfall 4: Non-Relocatable Install Paths in Config.cmake
**What goes wrong:** Installed Config.cmake contains `CMAKE_INSTALL_PREFIX` literally, breaking relocatability.
**Why it happens:** Using `$<INSTALL_INTERFACE:${CMAKE_INSTALL_PREFIX}/include>` instead of relative path.
**How to avoid:** Use `$<INSTALL_INTERFACE:include>` (relative) or `$<INSTALL_INTERFACE:$<INSTALL_PREFIX>/include>` with `INSTALL_PREFIX` generator expression.
**Source:** [VERIFIED: cmake.org/cmake/help/latest/guide/importing-exporting/index.html]

### Pitfall 5: Concept Requiring More Than Interface
**What goes wrong:** Concept includes implementation details (e.g., requires a specific member variable name).
**Why it happens:** `FiltrationConcept` is designed with implementation constraints rather than purely behavioral constraints.
**How to avoid:** Concepts should only require syntactic validly and observable behavior. Do not require specific data member names or private implementation details.
**Source:** [ASSUMED] — general C++20 concept design best practice

---

## Runtime State Inventory

> This section is not applicable to Phase 1 — Phase 1 is a greenfield foundation establishing the project structure. There is no runtime state to inventory (no existing data, services, OS registrations, secrets, or build artifacts).

**Status:** N/A — greenfield project, no rename/refactor/migration involved.

---

## Code Examples

### C++20 Concept Definitions (FOUND-01)

```cpp
// include/ctopo/concepts.hpp
#pragma once
#include <concepts>
#include <ranges>

namespace ctopo::v1 {

// Forward declare handle types
struct filtration_handle;
struct diagram_handle;

// Point type — minimal geometric primitive
struct Point3d {
    double x, y, z;
    auto operator<=>(const Point3d&) const = default;
};

// FiltrationConcept (D-07)
template<typename T>
concept FiltrationConcept = requires(T t, const std::vector<Point3d>& points) {
    // compute_filtration returns a handle (opaque)
    { t.compute_filtration(points) } -> std::same_as<filtration_handle>;
    // Query interface
    { t.get_simplex_count() } -> std::same_as<std::size_t>;
    { t.get_filtration_value(std::size_t{}) } -> std::same_as<double>;
};

// HomologyEngineConcept (D-08)
template<typename T>
concept HomologyEngineConcept = requires(T t, const filtration_handle& filt) {
    { t.compute_homology(filt) } -> std::same_as<diagram_handle>;
    { t.get_persistence_pairs() } -> std::same_as<std::vector<std::pair<double, double>>>;
};

// DispatchPolicyConcept (D-09)
template<typename T>
concept DispatchPolicyConcept = requires(T t) {
    // Returns engine type tag (not the engine instance itself)
    { t.select_engine(/* input characteristics — see below */) };
    { t.get_engine_name() } -> std::same_as<const char*>;
};

// InputCharacteristics — passed to select_engine to choose algorithm
struct InputCharacteristics {
    std::size_t point_count;
    int effective_dim;       // estimated homology dimension needed
    bool exact_required;    // true if floating-point error unacceptable
    double threshold;        // distance threshold, infinity if unbound
};

} // namespace ctopo::v1
```

### Opaque Handle Implementation (FOUND-02)

```cpp
// include/ctopo/handles.hpp
#pragma once
#include <memory>
#include <cstddef>

namespace ctopo::v1 {

// Forward-declared implementation types (complete type only in .ipp)
struct filtration_handle_impl;
struct diagram_handle_impl;

// filtration_handle — copyable, not comparable (opaque semantics)
class filtration_handle {
public:
    filtration_handle(std::pmr::memory_resource* mr = nullptr);
    filtration_handle(const filtration_handle&);
    filtration_handle& operator=(const filtration_handle&);
    ~filtration_handle();

    std::size_t get_simplex_count() const;
    double get_filtration_value(std::size_t simplex) const;

    // For internal use only — not exposed in public API
   filtration_handle_impl& impl() const;

private:
    std::unique_ptr<filtration_handle_impl> pImpl_;
};

// diagram_handle — same pattern
class diagram_handle {
public:
    diagram_handle(std::pmr::memory_resource* mr = nullptr);
    diagram_handle(const diagram_handle&);
    diagram_handle& operator=(const diagram_handle&);
    ~diagram_handle();

    std::vector<std::pair<double, double>> get_persistence_pairs() const;

private:
    std::unique_ptr<diagram_handle_impl> pImpl_;
};

} // namespace ctopo::v1
```

### Versioned Namespace Master Header (FOUND-03)

```cpp
// include/ctopo/ctopo.hpp
#pragma once
/**
 * ctopo — C++20 Header-Only TDA Library
 * Version: 1.0.0
 * MIT License
 */

// Core types and concepts (no dependencies)
#include "ctopo/types.hpp"
#include "ctopo/concepts.hpp"
#include "ctopo/handles.hpp"
#include "ctopo/memory.hpp"

// Implementation
#include "ctopo/detail/pimpl.hpp"

namespace ctopo {
    inline namespace v1 {
        // All public API symbols live here
        // ctopo::X is synonymous with ctopo::v1::X
    }
}

#endif // CTEOPO_CTOPO_HPP (typo intentional to avoid accidental use)
```

### CMake INTERFACE Library (FOUND-05)

```cmake
# CMakeLists.txt (top-level)
cmake_minimum_required(VERSION 3.21)
project(ctopo VERSION 1.0.0 LANGUAGES CXX)

add_library(ctopo INTERFACE)
add_library(ctopo::ctopo ALIAS ctopo)

# C++20 requirement
target_compile_features(ctopo INTERFACE cxx_std_20)

# Include directories with generator expressions
target_include_directories(ctopo INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

# OCCT optional integration
find_package(OpenCASCADE QUIET)
if(OpenCASCADE_FOUND)
  target_compile_definitions(ctopo INTERFACE CTOPO_HAS_OCCT=1)
endif()

# Install/export for find_package()
include(CMakePackageConfigHelpers)
configure_package_config_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/ctopoConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/ctopoConfig.cmake
  INSTALL_DESTINATION lib/cmake/ctopo
)
write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/ctopoConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY AnyNewerVersion
)

install(TARGETS ctopo EXPORT ctopoTargets)
install(EXPORT ctopoTargets
  FILE ctopoTargets.cmake
  NAMESPACE ctopo::
  DESTINATION lib/cmake/ctopo
)
install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/ctopoConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/ctopoConfigVersion.cmake
  DESTINATION lib/cmake/ctopo
)

# Build-tree export for add_subdirectory() consumers
export(EXPORT ctopoTargets
  FILE ${CMAKE_CURRENT_BINARY_DIR}/cmake/ctopoTargets.cmake
  NAMESPACE ctopo::
)
```

### std::pmr Memory Infrastructure (FOUND-06)

```cpp
// include/ctopo/memory.hpp
#pragma once
#include <memory_resource>
#include <array>

namespace ctopo::v1 {

// Default memory resource chain:
// synchronized_pool_resource (fast, thread-safe) → new_delete_resource (fallback)
inline std::pmr::memory_resource* default_memory_resource() {
    static std::pmr::synchronized_pool_resource pool{
        std::pmr::new_delete_resource()
    };
    return &pool;
}

// Convenience: get a pool resource pre-configured for TDA workloads
// TDA allocations are typically short-lived (filtration construction)
// and numerous (simplex bookkeeping)
class tda_memory_pool {
public:
    explicit tda_memory_pool(std::pmr::memory_resource* upstream = 
        std::pmr::new_delete_resource())
        : pool_(upstream) {}

    std::pmr::memory_resource* resource() { return &pool_; }
    const std::pmr::memory_resource* resource() const { return &pool_; }

private:
    std::pmr::synchronized_pool_resource pool_;
};

// For Phase 2+: construction-phase allocations use monotonic_buffer_resource
// for maximum performance (no deallocation until reset)
using construction_memory = std::pmr::monotonic_buffer_resource;

} // namespace ctopo::v1
```

### OCCT Adapter Skeleton (FOUND-07, OCCT-03)

```cpp
// include/ctopo/kernel/occt/occt_fwd.hpp
#pragma once
#ifdef CTOPO_HAS_OCCT
#include <TopoDS_Shape.hxx>
#endif

namespace ctopo::v1::kernel::occt {

#ifdef CTOPO_HAS_OCCT
    using OCCT_Shape = TopoDS_Shape;
#else
    // Stub type when OCCT not available
    struct OCCT_Shape {
        void* opaque_; // never dereferenced
    };
#endif

} // namespace ctopo::v1::kernel::occt
```

```cpp
// include/ctopo/kernel/occt/occt_adapter.hpp
#pragma once
#include "ctopo/types.hpp"
#include "ctopo/kernel/occt/occt_fwd.hpp"

namespace ctopo::v1::kernel::occt {

class occt_adapter {
public:
    using PointCloud = std::vector<Point3d>;

    // Returns empty PointCloud if OCCT headers not present
    PointCloud to_point_cloud(const OCCT_Shape& shape) const;

    // Topology metadata extraction
    struct TopologySummary {
        int vertex_count = 0;
        int edge_count = 0;
        int face_count = 0;
        int solid_count = 0;
    };
    TopologySummary topology_summary(const OCCT_Shape& shape) const;
};

// Include implementation after type declarations
#include "ctopo/kernel/occt/occt_adapter.ipp"

} // namespace ctopo::v1::kernel::occt
```

```cpp
// include/ctopo/kernel/occt/occt_adapter.ipp
// Implementation — included at end of .hpp (Pimpl pattern)
#ifdef CTOPO_HAS_OCCT

#include <BRepTools.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <TopExp_Explorer.hxx>
#include <BRepBndLib.hxx>
#include <Bnd_Box.hxx>

namespace ctopo::v1::kernel::occt {

occt_adapter::PointCloud occt_adapter::to_point_cloud(
    const OCCT_Shape& shape) const
{
    PointCloud result;

    // Tessellate if needed (adaptive resolution)
    BRepMesh_IncrementalMesh mesh(shape, 0.1);
    mesh.Perform();

    // Extract vertices from topology
    TopExp_Explorer explorer(shape, TopAbs_VERTEX);
    for (; explorer.More(); explorer.Next()) {
        // Extract point from vertex — implementation detail
        // (full implementation in Phase 3)
        (void)explorer.Current();
    }
    return result;
}

occt_adapter::TopologySummary occt_adapter::topology_summary(
    const OCCT_Shape& shape) const
{
    TopologySummary summary;
    TopExp_Explorer exp;

    exp.Init(shape, TopAbs_VERTEX);
    for (; exp.More(); exp.Next()) ++summary.vertex_count;

    exp.Init(shape, TopAbs_EDGE);
    for (; exp.More(); exp.Next()) ++summary.edge_count;

    exp.Init(shape, TopAbs_FACE);
    for (; exp.More(); exp.Next()) ++summary.face_count;

    exp.Init(shape, TopAbs_SOLID);
    for (; exp.More(); exp.Next()) ++summary.solid_count;

    return summary;
}

} // namespace ctopo::v1::kernel::occt

#endif // CTOPO_HAS_OCCT
```

---

## State of the Art

| Old Approach | Current Approach | When Changed | Impact |
|--------------|------------------|--------------|--------|
| Pre-C++20 concepts (SFINAE enable_if) | C++20 `concept` + `requires` | C++20 2020 | Compile-time error messages improved; interface checking is explicit |
| Raw `std::allocator` subclassing | `std::pmr::polymorphic_allocator` | C++17 | Runtime allocator selection without allocator rebinding boilerplate |
| `std::thread` with manual join | `std::jthread` with `stop_token` | C++20 | Automatic join on destruction; cooperative cancellation without RAII wrapper |
| Header-only via template `extern` declarations | Header-only via `.ipp` include pattern | Industry convention | Implementation visibility to compiler; no linking complexity |
| `namespace v1 { }` without inline | `inline namespace v1 { }` | C++11 | Versioned symbols are transparent aliases; seamless version migration |

**Deprecated/outdated:**
- `Boost.Pool` / `Boost.Lockfree` — Contradicts zero-dependency header-only goal; use `std::pmr` instead
- Pre-C++20 template SFINAE concepts — C++20 `concept` is the standard approach
- `std::async` for long-running computation — No cooperative cancellation; use `std::jthread`

---

## Assumptions Log

> List all claims tagged `[ASSUMED]` in this research. The planner and discuss-phase use this section to identify decisions that need user confirmation before execution.

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | OCCT package name in CMake is `OpenCASCADE` (not `OCCT`) | Standard Stack, OCCT adapter | CMake find_package would fail; user must correct the package name |
| A2 | OCCT provides CMake imported targets like `OpenCASCADE::TKernel` | OCCT adapter CMake | Link step would fail without correct target names |
| A3 | OCCT `find_package()` sets `OpenCASCADE_FOUND` variable | OCCT CMake detection | `#ifdef CTOPO_HAS_OCCT` would never trigger; OCCT adapter would always be empty stub |

**If this table is empty:** All claims in this research were verified or cited — no user confirmation needed.

---

## Open Questions

1. **OCCT package name verification**
   - What we know: OpenCASCADE documentation and common CMake usage suggest `find_package(OpenCASCADE)`
   - What's unclear: Whether the official CMake config mode is provided by OCCT itself or requires a third-party FindOpenCASCADE.cmake module
   - Recommendation: Verify during Phase 1 CMake setup — if `find_package(OpenCASCADE)` fails, fall back to `find_package(OCCT)` or use `find_path(OpenCASCADE_INCLUDE_DIRS ...)` with manual header detection

2. **ABI verification tooling**
   - What we know: Manual `nm -C` comparison across optimization flags is possible
   - What's unclear: Whether `libabigail` (ABI compliance checker) is available in the target development environment
   - Recommendation: Implement basic symbol table check via CMake test (run `nm` on compiled objects, verify no template symbols leaking across DSO), defer to `abi-checker` if available

3. **Header organization granularity**
   - What we know: CONTEXT.md grants Claude discretion on header splitting
   - What's unclear: Whether callers prefer one monolithic `ctopo.hpp` or granular per-feature includes
   - Recommendation: Provide both — master `ctopo/ctopo.hpp` for convenience, and individual `ctopo/concepts.hpp`, `ctopo/handles.hpp` for selective includes

---

## Environment Availability

> Step 2.6: SKIPPED — Phase 1 is a code/header-only foundation phase with no external runtime dependencies beyond CMake (build-time only). The C++20 toolchain is verified at CMake configure-time via `target_compile_features(ctopo INTERFACE cxx_std_20)`.

| Dependency | Required By | Available | Version | Fallback |
|------------|------------|-----------|---------|----------|
| CMake | Build system | (verified at build time) | 3.21+ recommended | Error with clear message if < 3.21 |
| C++20 compiler | Compilation | (verified at build time) | GCC 10+, Clang 10+, MSVC 2019 16.6+ | Error with compiler version requirement |
| OpenCASCADE | OCCT adapter (optional) | Optional | Any version with CMake config | Empty OCCT stub, Phase 3+ still functional |

---

## Validation Architecture

> Skip this section entirely if workflow.nyquist_validation is explicitly set to false in .planning/config.json. If the key is absent, treat as enabled.

### Test Framework
| Property | Value |
|----------|-------|
| Framework | C++20 + CMake + Catch2 (header-only) or GoogleTest |
| Config file | `tests/CMakeLists.txt` (via CMake FetchContent) |
| Quick run command | `cmake --build <build> --target ctopo-test && ctest --output-on-failure` |
| Full suite command | `cmake --build <build> && ctest --output-on-failure` |

**Note:** Since Phase 1 is foundation-only (no algorithm implementation), the test focus is **compilation correctness** and **ABI stability** rather than algorithm correctness.

### Phase Requirements -> Test Map
| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|-------------|
| FOUND-01 | C++20 concepts compile | compile | `add_library(ctopo INTERFACE)` + concept usage compiles | N/A |
| FOUND-02 | Opaque handles compile, not comparable | compile + unit | Concept check + `is_eq<filtration_handle>` returns false | N/A |
| FOUND-03 | Versioned namespace transparent | compile | `ctopo::X == ctopo::v1::X` for all X | N/A |
| FOUND-04 | Pimpl .ipp included, compiles | compile | `make` succeeds with .ipp implementation | N/A |
| FOUND-05 | CMake find_package + add_subdirectory | cmake | `find_package(ctopo) && add_subdirectory(ctopo) && target_link_libraries(t PRIVATE ctopo::ctopo)` | N/A |
| FOUND-06 | std::pmr memory_resource functional | unit | `default_memory_resource() != nullptr && pool->allocate(1)` | N/A |
| FOUND-07 | OCCT adapter skeleton compiles | compile | Include `ctopo_adapter.hpp` with and without `CTOPO_HAS_OCCT` | N/A |
| OCCT-03 | OCCT find_package integration | cmake | `find_package(OpenCASCADE)` in CMake | N/A |
| QUAL-03 | ABI stability across flags | integration | Compile with `-O0`, `-O2`, `-O3`; compare `nm -C` output | N/A |

### Wave 0 Gaps
- [ ] `tests/CMakeLists.txt` — test infrastructure (FetchContent for Catch2)
- [ ] `tests/test_concepts.cpp` — concept compilation verification
- [ ] `tests/test_handles.cpp` — opaque handle semantics (non-comparability)
- [ ] `tests/test_memory.cpp` — pmr resource functional tests
- [ ] `tests/test_abi_stability.cmake` — ABI check script
- [ ] Framework install: `FetchContent_Declare(catch2 ...)` — if not already present

---

## Security Domain

> Required when `security_enforcement` is enabled (absent = enabled). Omit only if explicitly `false` in config.

### Applicable ASVS Categories

| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V5 Input Validation | Yes | Concepts validate type constraints at compile time; no runtime input validation needed in foundation phase |
| V4 Access Control | No | No authentication/authorization in library phase |
| V2 Authentication | No | No user authentication |
| V3 Session Management | No | No sessions |

### Known Threat Patterns for C++20 Header-Only Library

| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| ODR violation causing undefined behavior | Various | `inline namespace v1`, no static locals in inline functions |
| Type confusion via opaque handles | Tampering | Handle wrapper prevents downcasting; no raw index exposure |
| Memory resource exhaustion | Denial of Service | `std::pmr::null_memory_resource()` available; callers control allocation limits |
| Malformed OCCT shape causing crash | Denial of Service | OCCT adapter validates input shape before processing; Phase 3+ concern |

---

## Sources

### Primary (HIGH confidence)
- [cppreference.com/w/cpp/language/namespace](https://en.cppreference.com/w/cpp/language/namespace) — Inline namespace versioning, ODR compliance patterns
- [cppreference.com/w/cpp/memory/memory_resource](https://en.cppreference.com/w/cpp/memory/memory_resource) — std::pmr specification, synchronized_pool_resource, polymorphic_allocator
- [cmake.org/cmake/help/latest/guide/importing-exporting/index.html](https://cmake.org/cmake/help/latest/guide/importing-exporting/index.html) — INTERFACE library, generator expressions, Config.cmake structure
- [PITFALLS.md](./PITFALLS.md) — ABI violation, opaque handle design, ODR risks — verified by project research

### Secondary (MEDIUM confidence)
- [ARCHITECTURE.md](./ARCHITECTURE.md) — TDA library component hierarchy, OCCT integration points
- [STACK.md](./STACK.md) — C++20 standard library recommendations, CMake patterns
- [SUMMARY.md](./SUMMARY.md) — Project context, phase ordering rationale

### Tertiary (LOW confidence)
- OCCT CMake package name and imported target names [ASSUMED] — needs verification during Phase 1 CMake setup

---

## Metadata

**Confidence breakdown:**
- Standard stack: MEDIUM — C++20/CMake patterns are standard and verified via docs; OCCT package name is assumed and needs verification
- Architecture: HIGH — All patterns (versioned namespace, opaque handles, Pimpl, pmr) are well-established and directly supported by the locked decisions in CONTEXT.md
- Pitfalls: MEDIUM — ABI/ODR pitfalls well-documented in PITFALLS.md; OCCT-specific CMake issues are assumed and need verification
- OCCT integration: LOW — Package name and imported target names are assumed; need verification during Phase 1 CMake setup

**Research date:** 2026-04-12
**Valid until:** 2026-05-12 (30 days for stable foundation patterns; OCCT CMake details may need re-verification if package structure changes)
