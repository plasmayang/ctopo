# Roadmap: ctopo

## Overview

This roadmap delivers a header-only C++20 TDA library for CAx kernel integration. The journey progresses from ABI-stable foundation (Phase 1), through a validated core algorithm pipeline (Phase 2), to runtime dispatch with OCCT integration (Phase 3), extended capabilities including alternative engines (Phase 4), and finally domain-specific APIs for shape recognition, feature extraction, and mesh analysis (Phase 5).

## Phases

- [x] **Phase 1: Foundation and ABI Stability** - Core types, concepts, opaque handles, CMake INTERFACE library, OCCT find_package integration (completed 2026-04-12)
- [ ] **Phase 2: Core Algorithm — Correctness First** - VietorisRips/LowerStar filtration, SimplexTree, sparse BoundaryMatrix, PHEngineRipser, PersistenceDiagram output
- [ ] **Phase 3: Runtime Dispatch and OCCT Integration** - std::variant dispatcher, OCCT adapter (BRep to point cloud), OCCT mesh demo
- [ ] **Phase 4: Extended Capabilities** - Cubical/Cech/Alpha filtrations, alternative homology engines, Wasserstein/Bottleneck distances
- [ ] **Phase 5: Domain API and Polish** - shape_recognition.hpp, feature_extraction.hpp, mesh_analysis.hpp, install targets

## Phase Details

### Phase 1: Foundation and ABI Stability
**Goal**: Users can integrate ctopo as a header-only dependency with ABI-stable API boundaries
**Depends on**: Nothing (first phase)
**Requirements**: FOUND-01, FOUND-02, FOUND-03, FOUND-04, FOUND-05, FOUND-06, FOUND-07, OCCT-03, QUAL-03
**Success Criteria** (what must be TRUE):
  1. C++20 concepts (FiltrationConcept, HomologyEngineConcept, DispatchPolicyConcept) compile correctly with C++20-compliant compiler
  2. External API uses opaque handles with no raw index exposure (verifiable by attempting to cast handle to integer)
  3. Versioned namespace (ctopo::v1) prevents ODR violations across DSO boundaries with different compilation flags
  4. CMake INTERFACE library integrates via both find_package() and add_subdirectory() without build conflicts
  5. std::pmr memory resources (synchronized_pool_resource, monotonic_buffer_resource) are available and functional
  6. OCCT BRep to point cloud adapter skeleton compiles and converts TopoDS_Shape to PointCloud
  7. ABI stability verified: symbols export consistently across different compile flags (debug/release, -fPIC variations)
**Plans**: 3 plans
**Plan list**:
- [x] 01-01-PLAN.md — Core types, concepts, handles, memory infrastructure
- [x] 01-02-PLAN.md — CMake INTERFACE library + OCCT adapter skeleton
- [x] 01-03-PLAN.md — Test infrastructure + ABI stability verification

### Phase 2: Core Algorithm — Correctness First
**Goal**: Users can compute valid 0D/1D persistent homology from point cloud or mesh data with results validated against Ripser
**Depends on**: Phase 1
**Requirements**: CORE-01, CORE-02, CORE-03, CORE-04, CORE-05, CORE-06, CORE-07, QUAL-01, QUAL-02
**Success Criteria** (what must be TRUE):
  1. VietarisRips filtration computes correct birth values for all simplices in a point cloud, verifiable against known test cases
  2. Lower-star filtration produces geometrically meaningful results for CAD mesh data (vertex function extends to edges/faces by lower envelope)
  3. SimplexTree correctly represents simplicial complex with vertex indices, edge connectivity, and face adjacencies accessible
  4. BoundaryMatrix uses sparse storage (CSR-style) avoiding O(n^2) dense explosion for complexes with >10K simplices
  5. PHEngineRipser computes 0D and 1D persistence pairs matching Ripser output within numerical tolerance (epsilon < 1e-6)
  6. PersistenceDiagram outputs birth-death pairs with dimension metadata in standard format
  7. Unit tests pass for core algorithm correctness, and memory sanitizers (asan/msan) report zero leaks
**Plans**: 7 plans (gap-closure: 4 additional plans)
**Plan list**:
- [x] 02-01-PLAN.md — Core storage infrastructure (SimplexTree + BoundaryMatrix)
- [x] 02-02-PLAN.md — Filtration implementations (VietorisRips + LowerStar)
- [x] 02-03-PLAN.md — PH engine + persistence diagram + Ripser validation
- [ ] 02-04-PLAN.md — Gap-closure: Fix PHEngineRipser H1 algorithm (CORE-05, CORE-07)
- [ ] 02-05-PLAN.md — Gap-closure: Fix diagram_handle PersistenceDiagram wrapper (CORE-06)
- [ ] 02-06-PLAN.md — Gap-closure: ASAN/UBSAN verification (QUAL-02)
- [ ] 02-07-PLAN.md — Gap-closure: LowerStar FiltrationConcept clarification (CORE-02)

### Phase 3: Runtime Dispatch and OCCT Integration
**Goal**: Users benefit from automatic algorithm selection and can analyze OCCT BRep geometry end-to-end
**Depends on**: Phase 2
**Requirements**: DISP-01, DISP-02, DISP-03, OCCT-01, OCCT-02
**Success Criteria** (what must be TRUE):
  1. Runtime dispatcher selects optimal Filtration + HomologyEngine based on input problem characteristics without user specification
  2. std::variant + visitor pattern correctly routes to appropriate engine at runtime
  3. OCCT adapter converts BRep topology (TopoDS_Shape) to point cloud for TDA analysis
  4. End-to-end OCCT mesh demo processes BRep input through to persistence diagram output
  5. OCCT find_package integration works in consumer projects with correct target linkage
**Plans**: 3 plans
**Plan list**:
- [ ] 03-01-PLAN.md — TBD (not yet planned)
- [ ] 03-02-PLAN.md — TBD (not yet planned)
- [ ] 03-03-PLAN.md — TBD (not yet planned)

### Phase 4: Extended Capabilities
**Goal**: Users can leverage advanced filtrations, alternative homology engines, and diagram distance metrics for sophisticated analysis
**Depends on**: Phase 3
**Requirements**: DISP-04, DISP-05, EXT-01, EXT-02, EXT-03, EXT-04, EXT-05, EXT-06
**Success Criteria** (what must be TRUE):
  1. Cubical filtration correctly processes voxel/grid data (cell-by-cell filtration assignment)
  2. Cech filtration produces correct results for point sets (cover-based filtration)
  3. Alpha Complex filtration preserves mesh geometry better than Vietaris-Rips for CAx workflows
  4. Alternative homology engines (PHEngineMatrix, PHEngineMorse) produce results matching PHEngineRipser baseline
  5. Wasserstein distance computes valid energy distance between two persistence diagrams
  6. Bottleneck distance computes valid supremum distance between two persistence diagrams
  7. std::jthread parallel infrastructure enables cooperative cancellation of long-running computations
**Plans**: 3 plans
**Plan list**:
- [ ] 04-01-PLAN.md — TBD (not yet planned)
- [ ] 04-02-PLAN.md — TBD (not yet planned)
- [ ] 04-03-PLAN.md — TBD (not yet planned)

### Phase 5: Domain API and Polish
**Goal**: Users can perform shape recognition, feature extraction, and mesh analysis through clean domain-specific APIs
**Depends on**: Phase 4
**Requirements**: DOM-01, DOM-02, DOM-03, DOM-04
**Success Criteria** (what must be TRUE):
  1. shape_recognition.hpp provides entry point for identifying topological features (loops, voids, connected components) in geometry
  2. feature_extraction.hpp provides API for extracting TDA-based features suitable for ML pipelines
  3. mesh_analysis.hpp provides API for analyzing mesh quality through topological lens
  4. CMake install targets successfully export library for system-wide deployment and find_package() consumption
**Plans**: 3 plans
**Plan list**:
- [ ] 05-01-PLAN.md — TBD (not yet planned)
- [ ] 05-02-PLAN.md — TBD (not yet planned)
- [ ] 05-03-PLAN.md — TBD (not yet planned)

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 1. Foundation | 3/3 | Complete    | 2026-04-12 |
| 2. Core Algorithm | 3/7 | In progress (gap-closure) | - |
| 3. Runtime Dispatch | 0/3 | Not started | - |
| 4. Extended Capabilities | 0/3 | Not started | - |
| 5. Domain API | 0/3 | Not started | - |
