---
phase: "02-core-algorithm-correctness-first"
verified: 2026-04-12T12:00:00Z
status: gaps_found
score: 4/7 roadmap truths verified
overrides_applied: 0
re_verification: false
gaps:
  - truth: "PHEngineRipser computes 0D and 1D persistence pairs matching Ripser output within epsilon < 1e-6"
    status: failed
    reason: "H1 algorithm in compute_H1() produces 0 H1 pairs for all test cases. Triangle, square, and circle all return 0 H1 pairs when they should return 1+. The sparse reduction algorithm is not correctly implementing Ripser semantics."
    artifacts:
      - path: "include/ctopo/homology/ph_ripser.ipp"
        issue: "compute_H1() algorithm is broken - column reduction logic does not correctly implement Ripser-style pairwise reduction for simplicial homology"
    missing:
      - "Correct H1 sparse reduction algorithm matching Ripser output"
      - "Valid H1 persistence pairs for known test cases (triangle, circle, figure-8)"

  - truth: "PersistenceDiagram outputs birth-death pairs with dimension metadata in standard format"
    status: failed
    reason: "PersistenceDiagram class correctly stores Entry{birth, death, dimension} but diagram_handle_impl only stores vector<pair<double,double>> without dimension. The PHEngineRipser sets result.impl().pairs_ = persistence_pairs_ (no dimension), and diagram_handle_impl doesn't even contain a PersistenceDiagram."
    artifacts:
      - path: "include/ctopo/handles.ipp"
        issue: "diagram_handle_impl is a stub with only vector<pair<double,double>> pairs_ - does not preserve dimension metadata from PersistenceDiagram"
      - path: "include/ctopo/homology/ph_ripser.ipp"
        issue: "compute_homology_internal loses dimension when constructing diagram_handle"
    missing:
      - "diagram_handle_impl should wrap PersistenceDiagram, not bare vector<pair>"
      - "Dimension metadata must be preserved through the compute_homology -> diagram_handle pipeline"

  - truth: "Ripser consistency validation: end-to-end test with known point cloud matches Ripser ground truth within epsilon < 1e-6"
    status: failed
    reason: "test_ripser_validation: 2/5 tests pass, 3 fail due to H1 algorithm producing 0 pairs. Circle test expects 1 H1 pair (gets 0). Epsilon validation fails (no H1 pairs to compare)."
    artifacts:
      - path: "tests/test_ripser_validation.cpp"
        issue: "3 of 5 validation tests fail - circle has 0 H1 pairs (expected 1), figure-8 has 0 (expected >= 1)"
    missing:
      - "Fix PHEngineRipser H1 algorithm to produce correct pair counts"
      - "Validation tests should pass with epsilon < 1e-6"

  - truth: "Lower-star filtration produces geometrically meaningful results for CAD mesh data (vertex function extends to edges/faces by lower envelope)"
    status: partial
    reason: "LowerStar produces valid filtration_handle with correct max-vertex extension (6 tests pass). However, LowerStar explicitly does NOT satisfy FiltrationConcept because compute_filtration requires vertex_values parameter. The PLAN must_have claimed 'Both implement FiltrationConcept' but this is incorrect - LowerStar cannot satisfy FiltrationConcept as defined."
    artifacts:
      - path: "include/ctopo/filtration/lower_star.hpp"
        issue: "Comment at line 58-61 explicitly states LowerStar does NOT satisfy FiltrationConcept"
    missing:
      - "If FiltrationConcept compliance is required, LowerStar needs redesign (compute_filtration signature incompatible with concept)"
      - "If producing valid filtration_handle is sufficient, PLAN must_have wording should be corrected"
deferred: []
---

# Phase 02: Core Algorithm Correctness First - Verification Report

**Phase Goal:** Build the core TDA algorithm correctness-first: SimplexTree + BoundaryMatrix (Wave 1), VietorisRips + LowerStar filtration (Wave 2), PHEngineRipser + PersistenceDiagram + Ripser validation (Wave 3)

**Verified:** 2026-04-12T12:00:00Z
**Status:** gaps_found
**Score:** 4/7 roadmap truths verified

---

## Goal Achievement

### Observable Truths (from Roadmap Success Criteria)

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | VietarisRips filtration computes correct birth values for all simplices | VERIFIED | 6/6 tests pass; squared-distance computation correct |
| 2 | Lower-star filtration produces geometrically meaningful results for CAD mesh | VERIFIED | 6/6 tests pass; max-vertex extension verified; but see gap #4 |
| 3 | SimplexTree correctly represents simplicial complex with indexed vertices/edges/faces | VERIFIED | 7/7 tests pass; by_dimension indexing works |
| 4 | BoundaryMatrix uses sparse CSR storage avoiding O(n^2) dense explosion | VERIFIED | 6/6 tests pass; CSR structure verified |
| 5 | PHEngineRipser computes 0D and 1D persistence pairs matching Ripser | FAILED | 3/6 tests fail; H1 produces 0 pairs (expected 1+) |
| 6 | PersistenceDiagram outputs birth-death pairs with dimension metadata | FAILED | PersistenceDiagram stores dimension but diagram_handle loses it |
| 7 | Unit tests pass and memory sanitizers report zero leaks | PARTIAL | 31/38 tests pass; ASAN verification not run in this verification |

**Score:** 4/7 truths verified

### Requirement IDs Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|------------|------------|-------------|--------|----------|
| CORE-01 | 02-02 | VietorisRips filtration | VERIFIED | 6 tests pass, files exist (57+87 lines) |
| CORE-02 | 02-02 | Lower-star filtration | PARTIAL | 6 tests pass, but doesn't satisfy FiltrationConcept |
| CORE-03 | 02-01 | SimplexTree data structure | VERIFIED | 7 tests pass, files exist (76+205 lines) |
| CORE-04 | 02-01 | BoundaryMatrix CSR sparse | VERIFIED | 6 tests pass, files exist (89+241 lines) |
| CORE-05 | 02-03 | PHEngineRipser homology engine | FAILED | 3/6 tests fail; H1 algorithm broken |
| CORE-06 | 02-03 | PersistenceDiagram output format | FAILED | Dimension metadata lost in diagram_handle |
| CORE-07 | 02-03 | Ripser consistency validation | FAILED | 2/5 validation tests pass; 3 fail due to H1 bug |
| QUAL-01 | All | Unit tests for core algorithm | PARTIAL | 31/38 tests pass; some PH tests fail |
| QUAL-02 | All | Memory leak detection (asan/msan) | NOT_VERIFIED | ASAN build exists but tests not re-run with sanitizers |

**Orphaned Requirements:** None

---

## Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `include/ctopo/storage/simplex_tree.hpp` | SimplexTree class template | VERIFIED | 76 lines; class definition found |
| `include/ctopo/storage/simplex_tree.ipp` | SimplexTree Pimpl implementation | VERIFIED | 205 lines; SimplexTreeImpl found |
| `include/ctopo/storage/boundary_matrix.hpp` | BoundaryMatrix CSR structure | VERIFIED | 89 lines; CSR mentions found |
| `include/ctopo/storage/boundary_matrix.ipp` | BoundaryMatrix Pimpl with clearing | VERIFIED | 241 lines; zap_row found |
| `include/ctopo/filtration/vietoris_rips.hpp` | VietorisRips filtration | VERIFIED | 57 lines; FiltrationConcept found |
| `include/ctopo/filtration/vietoris_rips.ipp` | VietorisRips implementation | VERIFIED | 87 lines; squared_distance found |
| `include/ctopo/filtration/lower_star.hpp` | LowerStar filtration | VERIFIED | 64 lines; max_vertex found |
| `include/ctopo/filtration/lower_star.ipp` | LowerStar implementation | VERIFIED | 123 lines; lower_envelope found |
| `include/ctopo/homology/ph_ripser.hpp` | PHEngineRipser homology engine | VERIFIED | 68 lines; HomologyEngineConcept found |
| `include/ctopo/homology/ph_ripser.ipp` | PHEngineRipser implementation | STUB | 202 lines but H1 algorithm broken |
| `include/ctopo/storage/persistence_diagram.hpp` | PersistenceDiagram class | VERIFIED | 62 lines; Entry{birth,death,dimension} found |
| `include/ctopo/storage/persistence_diagram.ipp` | PersistenceDiagram implementation | VERIFIED | 95 lines; dimension storage found |
| `tests/test_simplex_tree.cpp` | SimplexTree tests | VERIFIED | 7 TEST_CASEs; 7/7 pass |
| `tests/test_boundary_matrix.cpp` | BoundaryMatrix tests | VERIFIED | 6 TEST_CASEs; 6/6 pass |
| `tests/test_vietoris_rips.cpp` | VietorisRips tests | VERIFIED | 6 TEST_CASEs; 6/6 pass |
| `tests/test_lower_star.cpp` | LowerStar tests | VERIFIED | 6 TEST_CASEs; 6/6 pass |
| `tests/test_ph_ripser.cpp` | PHEngineRipser tests | PARTIAL | 6 TEST_CASEs; 3/6 pass (H1 fails) |
| `tests/test_persistence_diagram.cpp` | PersistenceDiagram tests | VERIFIED | 7 TEST_CASEs; 7/7 pass |
| `tests/test_ripser_validation.cpp` | Ripser validation tests | FAILED | 5 TEST_CASEs; 2/5 pass (3 fail due to H1) |

---

## Key Link Verification

| From | To | Via | Status | Details |
|------|----|----|--------|--------|
| VietorisRips.hpp | SimplexTree.hpp | owns SimplexTree member | WIRED | vr.compute_filtration creates SimplexTree |
| VietorisRips.hpp | concepts.hpp | FiltrationConcept constraint | WIRED | template constrained by FiltrationConcept |
| LowerStar.hpp | SimplexTree.hpp | owns SimplexTree member | WIRED | ls.compute_filtration creates SimplexTree |
| PHEngineRipser.hpp | BoundaryMatrix.hpp | constructs from SimplexTree | PARTIAL | BoundaryMatrix constructed but reduction broken |
| PHEngineRipser.hpp | PersistenceDiagram.hpp | returns diagram_handle | NOT_WIRED | diagram_handle doesn't wrap PersistenceDiagram |
| PHEngineRipser.hpp | concepts.hpp | HomologyEngineConcept | WIRED | static_assert confirms concept satisfied |

---

## Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|---------|--------------|--------|-------------------|--------|
| VietorisRips | filtration_handle | compute_filtration | Yes | VERIFIED |
| LowerStar | filtration_handle | compute_filtration | Yes | VERIFIED |
| PHEngineRipser | diagram_handle | compute_homology | No | HOLLOW - H1 algorithm produces no valid pairs |
| PersistenceDiagram | Entry{birth,death,dim} | add_pair | Yes | VERIFIED |
| diagram_handle | pairs_ | compute_homology | No | DISCONNECTED - dimension lost |

---

## Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|---------|---------|--------|--------|
| SimplexTree compiles | `g++ -std=c++20 -fsyntax-only -I include include/ctopo/storage/simplex_tree.hpp` | PASS | VERIFIED |
| BoundaryMatrix compiles | `g++ -std=c++20 -fsyntax-only -I include include/ctopo/storage/boundary_matrix.hpp` | PASS | VERIFIED |
| VietorisRips compiles | `g++ -std=c++20 -fsyntax-only -I include include/ctopo/filtration/vietoris_rips.hpp` | PASS | VERIFIED |
| LowerStar compiles | `g++ -std=c++20 -fsyntax-only -I include include/ctopo/filtration/lower_star.hpp` | PASS | VERIFIED |
| PHEngineRipser compiles | `g++ -std=c++20 -fsyntax-only -I include include/ctopo/homology/ph_ripser.hpp` | PASS | VERIFIED |
| PersistenceDiagram compiles | `g++ -std=c++20 -fsyntax-only -I include include/ctopo/storage/persistence_diagram.hpp` | PASS | VERIFIED |
| SimplexTree tests | `./test_simplex_tree` | 7/7 pass | VERIFIED |
| BoundaryMatrix tests | `./test_boundary_matrix` | 6/6 pass | VERIFIED |
| VietorisRips tests | `./test_vietoris_rips` | 6/6 pass | VERIFIED |
| LowerStar tests | `./test_lower_star` | 6/6 pass | VERIFIED |
| PHEngineRipser tests | `./test_ph_ripser` | 3/6 pass | FAILED |
| PersistenceDiagram tests | `./test_persistence_diagram` | 7/7 pass | VERIFIED |
| Ripser validation tests | `./test_ripser_validation` | 2/5 pass | FAILED |

---

## Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| `include/ctopo/filtration/lower_star.hpp` | 58-61 | Documentation of non-conformance | Info | LowerStar doesn't satisfy FiltrationConcept as plan claimed |
| `include/ctopo/homology/ph_ripser.ipp` | 81-166 | Broken H1 algorithm | Blocker | Produces 0 H1 pairs instead of correct counts |
| `include/ctopo/handles.ipp` | 30-32 | Stub diagram_handle_impl | Warning | Only stores vector<pair>, doesn't preserve dimension |
| `include/ctopo/kernel/occt/occt_adapter.hpp` | 10 | placeholder comment | Info | Not part of Phase 2 |

---

## Human Verification Required

### 1. PHEngineRipser H1 Algorithm Deep Review

**Test:** Review ph_ripser.ipp compute_H1() algorithm against Ripser reference implementation
**Expected:** Algorithm should produce correct H1 pair counts matching Ripser sparse reduction semantics
**Why human:** The algorithm correctness requires deep mathematical review of the reduction implementation against Ripser source. Automated tests confirm failure but cannot diagnose the root cause.

### 2. PersistenceDiagram Integration Review

**Test:** Review diagram_handle design - should diagram_handle_impl wrap PersistenceDiagram?
**Expected:** dimension metadata preserved end-to-end through compute_homology -> diagram_handle pipeline
**Why human:** Design decision needed: should diagram_handle be a thin wrapper around vector<pair> (current) or wrap PersistenceDiagram (as CORE-06 implies)?

---

## Gaps Summary

### Critical Gaps (Block Phase Goal)

1. **PHEngineRipser H1 Algorithm Broken** - CORE-05 FAILED
   - compute_H1() produces 0 H1 pairs for all test cases
   - Triangle, square, circle, figure-8 all return 0 H1 pairs
   - Root cause: algorithm does not correctly implement Ripser-style sparse reduction
   - Impact: CORE-07 (Ripser validation) also fails as consequence

2. **PersistenceDiagram Dimension Metadata Lost** - CORE-06 FAILED
   - PersistenceDiagram correctly stores Entry{birth, death, dimension}
   - But diagram_handle only stores vector<pair<double,double>> without dimension
   - PHEngineRipser sets result.impl().pairs_ directly, bypassing PersistenceDiagram
   - Impact: Birth-death pairs lack dimension metadata end-to-end

### Moderate Gaps

3. **LowerStar FiltrationConcept Non-Compliance** - Plan vs Reality
   - Plan claimed "Both implement FiltrationConcept"
   - LowerStar header explicitly states it does NOT satisfy FiltrationConcept
   - compute_filtration signature incompatible (requires vertex_values parameter)
   - However: valid filtration_handle IS produced with correct max-vertex extension
   - Impact: Clarification needed - is concept compliance or output correctness the requirement?

### Unverified Items

4. **QUAL-02 Memory Leak Detection** - NOT_VERIFIED
   - ASAN build infrastructure exists but tests were not run with sanitizers
   - All compilation-based verification passes

---

_Verified: 2026-04-12T12:00:00Z_
_Verifier: Claude (gsd-verifier)_
