# Project Research Summary

**Project:** C++20 Header-Only TDA Library for CAx Kernel Integration
**Domain:** Topology Data Analysis (TDA) Library Development
**Researched:** 2026-04-12
**Confidence:** MEDIUM

## Executive Summary

This project builds a header-only C++20 TDA library targeting CAx kernel integration, with Open CASCADE (OCCT) as the first integration target. Expert-built TDA libraries (Ripser, GUDHI, DIPHA) follow a consistent pipeline: geometry-to-point-cloud conversion, filtration construction, boundary matrix assembly, matrix reduction, and persistence diagram output. The key differentiator for this project is the combination of header-only zero-burden delivery, runtime algorithm dispatch (selecting the best engine per problem), and first-class OCCT integration. No existing library provides all three simultaneously.

The recommended stack relies entirely on C++20 standard library features (std::pmr, std::jthread, std::ranges) with zero external dependencies at runtime. CMake 3.21+ INTERFACE library pattern enables header-only packaging with proper find_package() support. The primary risk is getting core algorithm correctness wrong: boundary matrix reduction is subtle and implementations commonly have off-by-one errors or incorrectly implement clearing optimization. Second major risk is dense matrix explosion for large simplicial complexes -- sparse structures must be used from day one.

The architecture follows a layered pattern: domain-specific API layer, runtime dispatcher, pluggable computation engines (filtration + homology + distance), kernel adapters, and internal data structures. Implementation order should follow: core types and concepts first, then one complete filtration-to-diagram path, then runtime dispatch, then extended capabilities, then API refinement. Phase 1 must establish ABI stability (opaque handles, no raw indices exposed) and correct data structure choices before any algorithm implementation begins.

## Key Findings

### Recommended Stack

The stack is intentionally minimal. C++20 standard library provides all necessary abstractions: std::pmr for flexible memory allocation, std::jthread with stop_token for cancellable parallelism, and std::ranges for composable lazy algorithm pipelines. Zero external runtime dependencies is a first-class constraint, not an afterthought. CMake INTERFACE library pattern handles header-only distribution with proper install/export for consumer find_package() integration.

**Core technologies:**
- **CMake 3.21+** — Build system with FetchContent (3.14+) and PRESET (3.21+); INTERFACE library for header-only packaging
- **C++20** — Concepts, ranges, coroutines, jthread; the minimum language version; no pre-C++20 allowed
- **std::pmr** — Polymorphic memory allocators; synchronized_pool_resource for small object pooling, monotonic_buffer_resource for construction phases
- **std::jthread + atomics** — Cooperative cancellation via stop_token; atomic wait/notify; no external threading library needed
- **std::ranges** — Composable lazy algorithm evaluation; ideal for TDA filter-map-reduce patterns

### Expected Features

**Must have (table stakes):**
- **0D Persistent Homology** — Union-find efficient algorithm; connected components; must be O(n) not O(n^2)
- **1D Persistent Homology** — Loop/cycle detection; Vietoris-Rips + union-find fast path
- **Simplicial Complex Construction** — Vertex-edge-triangle representation; indexed access via SimplexTree
- **Filtration Assignment** — Distance-based (Euclidean) for geometric data; lower-star for CAD meshes
- **Persistence Diagram Output** — Birth-death pairs with dimension; standard format for downstream consumption
- **OCCT Mesh Demo** — Extract TopoDS_Shape to point cloud; validate integration story end-to-end

**Should have (competitive):**
- **Runtime Algorithm Selection** — Core differentiator; dispatch to best engine (Ripser-style sparse, matrix reduction, Morse-based) based on problem characteristics
- **Wasserstein/Bottleneck Distance** — Diagram comparison; required for ML feature pipelines
- **Alpha Complex Support** — Better geometry preservation than Vietoris-Rips for mesh-centric CAx work
- **Zero-Copy Bridge via ABI-Stable API** — Opaque handles; Pimpl pattern; no STL types across plugin boundary

**Defer (v2+):**
- Distributed/parallel computing (single-machine optimization first)
- Non-Euclidean metrics (restrict to L2 initially)
- Full high-dimensional PH beyond 2D (dimension restriction is essential optimization)
- Cubical complex (only if voxel use cases emerge)

### Architecture Approach

The architecture uses concept-constrained generics at API boundaries (C++20 concepts enforce interface compliance at compile time) combined with runtime dispatch via std::variant + visitor pattern for algorithm selection. Kernel adapters (OCCT first) isolate CAD-kernel-specific conversion from library internals. The data flow is strictly pipeline: geometry to point cloud to simplicial complex to boundary matrix to persistence pairs to diagram. Each stage is independent and stateless; results are cached in stage-specific data structures (SimplexTree, BoundaryMatrix, PersistenceDiagram).

**Major components:**
1. **User API Layer** — Domain-specific entry points (ShapeRecognition, FeatureExtraction, MeshAnalysis); thin wrappers over internal components
2. **Runtime Dispatcher** — std::variant-based algorithm selection; policy classes query context to choose optimal Filtration + HomologyEngine
3. **Filtration Module** — VietorisRips (primary), Cubical, Cech; all implement FiltrationConcept
4. **Homology Engines** — PHEngineRipser (sparse, 0D/1D optimized), PHEngineMatrix (exact), PHEngineMorse (high-dim); selected at runtime
5. **Kernel Adapter** — OCCTAdapter converts BRep to PointCloud; concept-constrained so future kernels are addable
6. **Data Structures** — SimplexTree (indexed simplicial complex), BoundaryMatrix (sparse CSR-like), PersistenceDiagram (output)

### Critical Pitfalls

1. **Incorrect Persistence Pair Computation** — Boundary matrix reduction is subtle; clearing optimization has off-by-one risks; must validate against Ripser output before declaring correctness. Phase 2 must establish correctness or everything built on top is invalid.

2. **Dense Matrix Explosion** — Naive dense storage is O(n^2) and explodes at 10K simplices. Sparse structures (PHAT-style brick/heap) mandatory from day one. Recovery cost is very high (complete data structure redesign).

3. **ABI Violation via Template Instantiation** — Header-only with inline definitions causes ODR violations across DSO boundaries if static locals exist or compilation flags differ. Use explicit inline, versioned namespaces, opaque handles for externally visible entities. Phase 1 must establish these constraints.

4. **Exposing Raw Indices as Handles** — Once users cast raw indices to access simplex data, internal refactoring becomes impossible without breaking ABI. All externally visible entities must use opaque handles. Phase 1 API design prevents this.

5. **Wrong Filtration Semantics for CAD Geometry** — Lower-star filtration is standard for CAD meshes; wrong filtration (e.g., weight-based for point clouds) produces geometrically meaningless results. Filtration choice must be explicit in API.

## Implications for Roadmap

Based on research, suggested phase structure:

### Phase 1: Foundation and ABI Stability
**Rationale:** Architecture decisions with long-term consequences must be established before any algorithm implementation. ABI instability cannot be patched later without breaking compatibility.
**Delivers:** Core types, concepts, opaque handles, ABI-stable API boundary, CMake INTERFACE library setup, project structure
**Addresses:** Opaque handle design, no raw indices in API, inline template discipline, versioned namespaces, OCCT adapter skeleton
**Avoids:** Pitfalls 3 (ABI violation), 5 (unstable API), 7 (endianness in I/O)
**Research flag:** MEDIUM — ABI design is well-understood but OCCT-specific integration details need verification during this phase

### Phase 2: Core Algorithm — Correctness First
**Rationale:** One complete filtration-to-diagram path must exist and be validated against Ripser before optimization or alternative engines. Data structure choices (sparse vs dense) are fundamental and cannot be changed later without major API breakage.
**Delivers:** VietorisRips filtration, SimplexTree, BoundaryMatrix (sparse), PHEngineRipser (0D/1D), PersistenceDiagram output, correctness test suite against Ripser
**Uses:** std::pmr for memory, std::jthread for single-threaded initial implementation
**Avoids:** Pitfalls 1 (incorrect pairs), 2 (dense matrix), 4 (wrong filtration), 8 (numerical precision)
**Research flag:** HIGH — Ripser's clearing optimization details need careful study; boundary matrix data structure selection critical

### Phase 3: Runtime Dispatch and OCCT Integration
**Rationale:** With a validated single engine path, adding runtime dispatch enables algorithm selection without multiple implementations in user code. OCCT adapter validates the integration story end-to-end.
**Delivers:** Runtime dispatcher (std::variant + visitor), OCCT adapter (BRep to point cloud), OCCT mesh demo (shape analysis example)
**Implements:** Kernel adapter pattern, dispatch.hpp
**Avoids:** Anti-pattern of premature engine instantiation (construct only selected engine)

### Phase 4: Extended Capabilities
**Rationale:** Extended filtrations (Cubical, Cech), alternative homology engines (matrix reduction, Morse-based), and distance engines (Wasserstein, Bottleneck) build on stable internal interfaces from Phase 2.
**Delivers:** Cubical/Cech filtrations, PHEngineMatrix, PHEngineMorse, Wasserstein/Bottleneck distance engines, Alpha Complex support
**Uses:** Thread pool for parallel filtration where std::jthread proves insufficient
**Research flag:** MEDIUM — TBB evaluation only if profiling shows std::jthread insufficient for parallel filtration

### Phase 5: API Refinement
**Rationale:** Domain-specific APIs (ShapeRecognition, FeatureExtraction, MeshAnalysis) are thin wrappers over internal components. Finalize last once internal stability is proven.
**Delivers:** shape_recognition.hpp, feature_extraction.hpp, mesh_analysis.hpp, documentation, install/export support

### Phase Ordering Rationale

- Core types and concepts before algorithms (Phase 1 before Phase 2) — type system must be stable before implementation begins
- One complete path before optimization or alternatives (Phase 2 before Phase 3) — correctness baseline established before adding selection logic
- Dispatcher before extended engines (Phase 3 before Phase 4) — framework in place before populating variant type list
- Domain APIs last (Phase 5) — thin wrappers over proven internals

### Research Flags

Phases likely needing deeper research during planning:
- **Phase 2:** Boundary matrix data structure selection (PHAT brick vs heap vs bitpivoting); clearing optimization implementation details — niche TDA knowledge, limited documentation
- **Phase 4:** Morse-based homology engine; parallel filtration strategies — requires profiling data not available during research

Phases with standard patterns (skip research-phase):
- **Phase 1:** CMake INTERFACE library setup — well-documented, standard patterns
- **Phase 3:** OCCT adapter (BRep topology) — OCCT documentation is comprehensive
- **Phase 5:** Domain API wrappers — thin wrappers, low technical risk

## Confidence Assessment

| Area | Confidence | Notes |
|------|------------|-------|
| Stack | MEDIUM | C++20 standard library features well-documented; Ripser/CMake details verified; OCCT adapter specifics need validation |
| Features | MEDIUM | Feature landscape from training data (6-18 months stale); WebSearch unavailable during research; competitor analysis from public repos |
| Architecture | MEDIUM | Layered pattern matches GUDHI/TTK; Ripser lean design verified; OCCT integration details from OCCT docs |
| Pitfalls | MEDIUM-LOW | Some pitfalls inferred from implementation patterns rather than explicit documentation; Ripser clearing optimization undocumented; validate with TDA experts |

**Overall confidence:** MEDIUM

### Gaps to Address

- **Ripser clearing optimization details:** No explicit documentation found; implementation requires careful code study or expert consultation before Phase 2
- **PHAT boundary matrix data structure tradeoffs:** Brick, naive, heap, bitpivoting各有优劣; profiling needed to choose correctly
- **OCCT BRep-to-point-cloud efficiency:** Tessellation quality vs performance tradeoff; need real-world mesh inputs to validate
- **Feature priority validation:** Prioritization matrix based on training data; need CAx vendor input to confirm or reorder
- **Numerical precision for CAD geometries:** Grid-based CAD data with integer coordinates may need different epsilon strategy than floating-point point clouds

## Sources

### Primary (HIGH confidence)
- CMake Documentation (cmake.org) — FetchContent, INTERFACE library, export/install patterns
- cppreference: C++ thread and memory — std::jthread, std::pmr, std::atomic specifications
- Ripser GitHub (github.com/Ripser/ripser) — verified header-only C++, clearing optimization presence
- DIPHA GitHub (github.com/DIPHA/dipha) — dualization overhead, PHAT data structure references
- GUDHI GitHub (github.com/GUDHI/gudhi-devel) — modular TDA architecture, algorithm coverage
- OCCT Documentation (dev.opencascade.org) — BRep architecture, topology exploration

### Secondary (MEDIUM confidence)
- scikit-tda documentation — general TDA library considerations, Hera usage patterns
- TTK (Topology Tool Kit) — multi-API TDA framework patterns
- PHAT library (referenced by DIPHA) — boundary matrix data structure evolution

### Tertiary (LOW confidence)
- Ripser clearing optimization specifics — inferred from code inspection, not documented
- GUDHI alpha complex implementation details — not verified from source
- Numerical precision thresholds — inferred from general floating-point concerns

---
*Research completed: 2026-04-12*
*Ready for roadmap: yes*
