# Architecture Research

**Domain:** TDA (Topology Data Analysis) C++ Library
**Researched:** 2026-04-12
**Confidence:** MEDIUM

## Standard Architecture

### System Overview

```
+--------------------------------------------------------------------------------------+
|                              User API Layer                                          |
|  +------------------------+  +------------------------+  +------------------------+  |
|  |  ShapeRecognition API  |  | FeatureExtraction API  |  |  MeshAnalysis API      |  |
|  +------------+-----------+  +------------+-----------+  +------------+-----------+  |
+---------------+-------------------------+-------------------------+-----------------+
                |                         |                         |
                v                         v                         v
+--------------------------------------------------------------------------------------+
|                         Runtime Dispatcher                                           |
|  +--------------------------------------------------------------------------------------+
|  |  AlgorithmSelector: queries context → selects optimal HomologyEngine + Filtration  |
|  +--------------------------------------------------------------------------------------+ |
+--------------------------------------------------------------------------------------+ |
                |                         |                         |                   |
                v                         v                         v                   |
+--------------------------------------------------------------------------------------+
|                         Computation Layer                                            |
+------------------------+  +------------------------+  +-----------------------------+
|   Filtration Module    |  |   Homology Engine(s)   |  |   Distance Engine(s)       |
|  +------------------+  |  | +--------------------+ |  | +------------------------+ |
|  | VietorisRips     |  |  | | PH (Ripser-style)  |  |  | | Wasserstein            | |
|  | Cubical          |  |  | | PH (Matrix Red.)   |  |  | | Bottleneck             | |
|  | Cech             |  |  | | PH (Morse-based)   |  |  | +------------------------+ |
|  +------------------+  |  | +--------------------+ |  +-----------------------------+
+------------------------+  +------------------------+  +-----------------------------+
                |                         |                         |
                +-------------------------+-------------------------+
                                          |
                                          v
+--------------------------------------------------------------------------------------+
|                         Kernel Integration Layer                                     |
|  +------------------------+  +------------------------+  +------------------------+  |
|  |  OCCT Adapter          |  |  Generic Adapter       |  |  User-Provided         |  |
|  |  (BRep → Filtration)   |  |  (PointCloud → ...)    |  |  (Custom Geometry)     |  |
|  +------------------------+  +------------------------+  +------------------------+  |
+--------------------------------------------------------------------------------------+
|                         Data Structures (Internal)                                   |
|  +------------------------+  +------------------------+  +------------------------+  |
|  |  SimplexTree           |  |  BoundaryMatrix       |  |  PersistenceDiagram    |  |
|  +------------------------+  +------------------------+  +------------------------+  |
+--------------------------------------------------------------------------------------+
```

### Component Responsibilities

| Component | Responsibility | Typical Implementation |
|-----------|----------------|------------------------|
| **User API Layer** | Expose domain-specific interfaces (ShapeRecognition, FeatureExtraction, MeshAnalysis) | Header-only C++20 concepts + inline functions |
| **Runtime Dispatcher** | Select optimal algorithm based on context (dimension, data size, precision needs) | `std::variant` + visitor pattern + policy classes |
| **Filtration Module** | Build filtered simplicial complex from input geometry | Template-free implementation with concept constraints |
| **Homology Engine(s)** | Compute persistent homology from filtration | Interchangeable implementations (Ripser-style, Matrix Reduction, Morse-based) |
| **Distance Engine(s)** | Compute Wasserstein/bottleneck distances between diagrams | Pluggable algorithms ( Hera, auction algorithm ) |
| **Kernel Integration Layer** | Convert CAD kernel topology/geometry to library's internal representation | Kernel-specific adapters (OCCT, generic) |
| **SimplexTree** | Indexed representation of simplicial complex | `std::vector` + Robinhood hashing for edges |
| **BoundaryMatrix** | Filtration-indexed boundary operators | Sparse matrix (CSR-like) or compression schemes |
| **PersistenceDiagram** | Output format: birth-death pairs | `std::vector<std::pair<double, double>>` + metadata |

## Recommended Project Structure

```
ctopo/
├── ctopo.hpp                    # Master include header
├── ctopo/
│   ├── api/
│   │   ├── shape_recognition.hpp
│   │   ├── feature_extraction.hpp
│   │   └── mesh_analysis.hpp
│   ├── core/
│   │   ├── concepts.hpp         # C++20 concepts for type constraints
│   │   ├── types.hpp            # Core type aliases
│   │   └── dispatch.hpp         # Runtime algorithm dispatcher
│   ├── filtration/
│   │   ├── filtration.hpp       # Base filtration interface
│   │   ├── vietoris_rips.hpp
│   │   ├── cubical.hpp
│   │   └── cech.hpp
│   ├── homology/
│   │   ├── homology_engine.hpp  # Abstract base / concept
│   │   ├── ph_ripser.hpp        # Ripser-style (sparse)
│   │   ├── ph_matrix.hpp        # Matrix reduction
│   │   └── ph_morse.hpp         # Morse-based reduction
│   ├── distance/
│   │   ├── distance_engine.hpp
│   │   ├── wasserstein.hpp
│   │   └── bottleneck.hpp
│   ├── kernel/
│   │   ├── kernel_adapter.hpp   # Concept for kernel adapters
│   │   └── occt_adapter.hpp     # Open CASCADE adapter
│   └── storage/
│       ├── simplex_tree.hpp
│       ├── boundary_matrix.hpp
│       └── persistence_diagram.hpp
└── examples/
    └── occt_integration/
        └── shape_analysis.cpp
```

### Structure Rationale

- **`ctopo/` subdirectory:** Avoids header-only clutter in parent directory; matches common header-only library conventions (nlohmann/json, spdlog)
- **`api/`:** Domain-specific entry points; separates "what user asks" from "how we compute"
- **`core/`:** Minimal, stable interfaces (concepts, types, dispatch); no algorithm details
- **`filtration/`:** Pluggable filtration algorithms; all implement common `FiltrationConcept`
- **`homology/`:** Interchangeable homology engines; selected at runtime based on problem characteristics
- **`kernel/`:** Kernel adapters isolate CAD-kernel-specific code; new kernels = new adapters
- **`storage/`:** Low-level data structures; users rarely interact directly

## Architectural Patterns

### Pattern 1: Concept-Constrained Generics (C++20)

**What:** Use C++20 concepts to constrain template parameters without runtime overhead.
**When to use:** API boundaries where type safety matters but runtime polymorphism adds cost.
**Trade-offs:** Compile-time checking is strict; error messages can be verbose.

**Example:**
```cpp
template<typename T>
concept FiltrationGenerator = requires(T t, const auto& input) {
    { t.generate(input) } -> std::same_as<SimplexTree>;
    { t.dimension_bound() } -> std::convertible_to<int>;
};

template<FiltrationGenerator F>
class PersistentHomology {
    F filtration_;
public:
    // Concept ensures F satisfies interface at compile time
    PersistenceDiagram compute() { ... }
};
```

### Pattern 2: Runtime Dispatch via `std::variant` + Visitor

**What:** Select algorithm implementation at runtime using `std::variant` and `std::visit`.
**When to use:** Need runtime flexibility with zero heap allocation and no inheritance overhead.
**Trade-offs:** Type list is fixed at compile time; adding new variants requires recompilation.

**Example:**
```cpp
using HomologyEngine = std::variant<
    PHEngineRipser,
    PHEngineMatrix,
    PHEngineMorse
>;

struct EngineSelector {
    HomologyEngine operator()(const DispatchContext& ctx) const {
        if (ctx.dimension <= 1 && ctx.point_count < 10000)
            return PHEngineRipser{};
        if (ctx.require_exact && ctx.dimension <= 2)
            return PHEngineMatrix{};
        return PHEngineMorse{};
    }
};

PersistenceDiagram compute(const SimplexTree& st, const DispatchContext& ctx) {
    auto engine = std::visit(EngineSelector{}, ctx);
    return std::visit([&st](auto& e) { return e.compute(st); }, engine);
}
```

### Pattern 3: Kernel Adapter Pattern

**What:** Abstract CAD kernel integration behind a concept-constrained interface.
**When to use:** Supporting multiple CAD kernels (OCCT, ACIS, Parasolid) with unified API.
**Trade-offs:** Adapter per kernel needed; some operations may not map cleanly.

**Example:**
```cpp
template<typename Adapter>
concept KernelAdapter = requires(Adapter a, const typename Adapter::Shape& shape) {
    { a.to_point_cloud(shape) } -> std::convertible_to<PointCloud>;
    { a.topology_summary(shape) } -> TopologySummary;
};

class OCCTAdapter {
public:
    using Shape = TopoDS_Shape;
    using PointCloud = std::vector<Pnt3d>;
    
    PointCloud to_point_cloud(const Shape& shape) const;
    TopologySummary topology_summary(const Shape& shape) const;
};
```

### Pattern 4: Inline Implementation (Header-Only)

**What:** Template implementations in headers with explicit instantiation guards.
**When to use:** Header-only constraint with build system integration needs.
**Trade-offs:** Faster iteration; compilation times can increase without unity builds.

**Example:**
```cpp
// In ctopo/homology/ph_ripser.hpp
#pragma once
#include "ctopo/core/types.hpp"

namespace ctopo::homology {

// Inline implementation in header
template<FiltrationGenerator F>
class PHRipserEngine {
public:
    explicit PHRipserEngine(const F& filtration) : filtration_(filtration) {}
    
    // Implementation in header - no separate .cpp needed
    PersistenceDiagram compute() const {
        // ... Ripser-style algorithm
    }
    
private:
    const F& filtration_;
};

} // namespace ctopo::homology
```

## Data Flow

### Primary Data Flow: Shape Analysis

```
[OCCT Shape (BRep)]
    │
    ▼
[OCCTAdapter.to_point_cloud()]        ← topology + geometry extraction
    │
    ▼ (PointCloud)
[RuntimeDispatcher.analyze()]         ← context assessment
    │
    ▼ (DispatchContext)
[AlgorithmSelector.select()]           ← chooses Filtration + HomologyEngine
    │
    ├──▶ [VietorisRipsFiltration]     ← builds simplicial complex
    │       │
    │       ▼ (SimplexTree)
    │
    └──▶ [PHEngineRipser]             ← computes persistence
            │
            ▼ (PersistenceDiagram)
[ShapeRecognitionAPI.format()]        ← domain-specific output
    │
    ▼ (ShapeSignature)
```

### State Management

TDA computations are fundamentally **stateless** — the filtration and homology stages transform input data without retaining state between calls. However:

```
[Input Geometry] ──▶ [SimplexTree] ──▶ [BoundaryMatrix] ──▶ [PersistencePairs] ──▶ [Diagram]

Each stage is:
- Independent (can be streamed)
- Discardable after next stage consumes it
- Re-computable from previous stage if needed
```

### Key Data Flows

1. **Filtration Flow:** Geometry → Point Cloud → Simplicial Complex → Indexed Filtration. Filtration is the expensive precomputation; result is cached in SimplexTree.

2. **Homology Flow:** SimplexTree → Boundary Matrix → Reduction → Persistence Pairs. The reduction is where most computation time lives; engines differ in reduction strategy.

3. **Distance Flow:** Two Persistence Diagrams → Distance Matrix → Distance Value. Optional post-processing for comparing results across algorithms.

## Scaling Considerations

| Scale | Architecture Adjustments |
|-------|--------------------------|
| Single shape (<10K vertices) | Single-threaded, Ripser-style sparse engine sufficient |
| Moderate (10K-1M vertices) | Parallel filtration (thread pool), consider Morse-based engine for high dimensions |
| Large (1M+ vertices) | Out-of-core computation, distributed homology (cf. DIPHA), or mesh decimation pre-processing |
| Batch processing | Streaming API, shared SimplexTree for similar complexes |

### Scaling Priorities

1. **First bottleneck: Filtration generation.** Vietoris-Rips at scale is O(n^2) distance computation. Mitigation: use cover complex (Cech) for lower memory, or downsample first.

2. **Second bottleneck: Matrix reduction.** High-dimensional homology requires boundary matrix operations. Mitigation: use clearing optimizations (Ripser), or dual computation.

## Anti-Patterns

### Anti-Pattern 1: Premature Engine Instantiation

**What people do:** Creating all homology engines upfront, then selecting at runtime.
**Why it's wrong:** Each engine holds its own data structures; memory scales with number of engines, not just the selected one.
**Do this instead:** Use `std::variant<EngineA, EngineB, EngineC>` and construct only the selected engine.

### Anti-Pattern 2: Monolithic `compute_persistent_homology()`

**What people do:** Single function taking input directly to output.
**Why it's wrong:** No way to inspect intermediate results (SimplexTree, BoundaryMatrix); no caching; no algorithm swapping.
**Do this instead:** Expose pipeline stages through concepts, allowing users to plug in custom filtration or post-processing.

### Anti-Pattern 3: Heap Allocation in Hot Paths

**What people do:** Using `std::shared_ptr` or `std::unique_ptr` extensively in computation kernels.
**Why it's wrong:** Persistent homology manipulates millions of simplices; heap overhead dominates.
**Do this instead:** Use `std::vector` with reserved capacity;Robinhood hash maps for edge lookups; arena allocators for reduction steps.

### Anti-Pattern 4: Ignoring Kernel Adapter Boundaries

**What people do:** Coupling CAD kernel types throughout the library.
**Why it's wrong:** Breaks the "header-only, zero dependency" promise; users with different kernels must vendor-include or patch.
**Do this instead:** All kernel-specific conversion happens at API boundary; internal types are library-owned only.

## Integration Points

### External Services / Libraries

| Service | Integration Pattern | Notes |
|---------|---------------------|-------|
| Open CASCADE (OCCT) | Kernel adapter in `kernel/occt_adapter.hpp` | First-class demo; BRep → PointCloud conversion |
| Other CAD kernels | Kernel adapter implementing `KernelAdapter` concept | Not in initial scope; interface stable |
| Python (future) | pybind11 or CFFI bindings over C API | Not in initial scope |
| ParaView/VTK | TTK-style VTK/C++ filters | Not in initial scope; long-term viz integration |

### Internal Boundaries

| Boundary | Communication | Notes |
|----------|---------------|-------|
| API Layer ↔ Dispatcher | C++20 concept constraints, return types | No runtime coupling |
| Dispatcher ↔ Engines | `std::variant` + `std::visit` | Type-safe runtime dispatch |
| Filtration ↔ Homology | `SimplexTree` data structure | Filtration output = Homology input |
| Kernel Adapter ↔ Core | `PointCloud`, `TopologySummary` | Adapter returns library types |

### OCCT-Specific Integration

```
OCCT BRep Shape
    │
    ├──▶ BRepTools::Close()        ── ensure validity
    │
    ├──▶ BRepMesh_IncrementalMesh  ── tessellate if needed (for VR complex)
    │
    ├──▶ TopExp_Explorer           ── traverse topology (Vertex, Edge, Face)
    │
    └──▶ BRepAdaptor_Curve/Surface  ── extract geometry for point sampling
```

**Key OCCT considerations:**
- Shapes must be valid (use `BRepCheck_Analyzer` before processing)
- Non-manifold topology requires special handling in filtration
- Tessellation quality affects VR complex resolution

## Build Order Implications

Based on dependencies, suggested implementation order:

```
Phase 1: Core Infrastructure
    │
    ├── concepts.hpp               ← define constraints first
    ├── types.hpp                   ← establish type aliases
    ├── persistence_diagram.hpp    ← simplest output type
    │
    ▼
Phase 2: Basic Filtration + Single Engine
    │
    ├── vietoris_rips.hpp          ← primary filtration
    ├── simplex_tree.hpp           ← filtration output format
    │
    ├── boundary_matrix.hpp        ← homology input
    ├── ph_ripser.hpp              ← first homology engine
    │
    ▼
Phase 3: Runtime Dispatch
    │
    ├── dispatch.hpp               ← runtime algorithm selection
    ├── occt_adapter.hpp           ← first kernel adapter
    │
    ▼
Phase 4: Extended Capabilities
    │
    ├── cubical.hpp / cech.hpp    ← additional filtrations
    ├── ph_matrix.hpp / ph_morse.hpp ← alternative engines
    ├── wasserstein.hpp / bottleneck.hpp ← distance engines
    │
    ▼
Phase 5: API Refinement
    │
    ├── shape_recognition.hpp
    ├── feature_extraction.hpp
    └── mesh_analysis.hpp
```

**Rationale:**
- Core types before algorithms (Phase 1)
- One complete path (filtration → homology → output) before optimization (Phase 2)
- Runtime dispatch enables algorithm selection without multiple implementations in user code (Phase 3)
- Extended capabilities build on stable internal interfaces (Phase 4)
- Domain APIs are thin wrappers over internal components; finalize last (Phase 5)

## Sources

- Ripser repository: https://github.com/Ripser/ripser (lean single-file implementation, clearing optimization)
- GUDHI: https://github.com/GUDHI/gudhi (modular TDA library with skeleton trees)
- DIPHA: https://github.com/DIPHA/dipha (distributed persistence homology)
- TTK (Topology Tool Kit): https://github.com/topology-tool-kit/ttk (multi-API TDA framework)
- OCCT Documentation: https://dev.opencascade.org/doc/overview/html/ (BRep architecture)
- EnTT architecture: https://github.com/skypjack/entt (header-only library patterns)
- Persistent Homology Pipeline: Academic survey sources (Barannikov, Edelsbrunner, Zomorodian-Carlsson algorithms)

---

*Architecture research for: TDA C++ Library*
*Researched: 2026-04-12*
