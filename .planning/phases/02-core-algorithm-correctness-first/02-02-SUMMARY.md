---
phase: "02-core-algorithm-correctness-first"
plan: "02"
subsystem: filtration
tags: [c++20, vietoris-rips, lower-star, simplex-tree, tda, filtration]

# Dependency graph
requires:
  - phase: "01-foundation-and-abi-stability"
    provides: "ctopo::v1 namespace, Point3d, simplex_id_t, FiltrationConcept, handles, memory infrastructure"
provides:
  - "VietorisRips filtration implementing FiltrationConcept with squared-distance edge weights"
  - "LowerStar filtration for CAD mesh scalar fields via max-vertex extension"
  - "Unit tests for VietorisRips (6 cases) and LowerStar (6 cases)"
affects: [phase-02-core-algorithm-correctness-first]

# Tech tracking
tech-stack:
  added: []
  patterns: [pimpl idiom for filtration classes, handle wiring via non-owning pointer]

key-files:
  created:
    - include/ctopo/filtration/vietoris_rips.hpp
    - include/ctopo/filtration/vietoris_rips.ipp
    - include/ctopo/filtration/lower_star.hpp
    - include/ctopo/filtration/lower_star.ipp
    - tests/test_vietoris_rips.cpp
    - tests/test_lower_star.cpp
  modified:
    - include/ctopo/handles.ipp
    - include/ctopo/ctopo.hpp
    - tests/CMakeLists.txt

key-decisions:
  - "VietorisRips: squared Euclidean distance (no sqrt) per D-23 for precision"
  - "filtration_handle_impl: non-owning SimplexTree pointer for query delegation"
  - "LowerStar: max-vertex extension for edge/face filtration values (lower envelope)"
  - "LowerStar: separate API from FiltrationConcept (requires vertex_values parameter)"

patterns-established:
  - "Pattern: Filtration class owns SimplexTree, wraps with filtration_handle via set_tree()"
  - "Pattern: compute_filtration resets tree with monotonic_buffer_resource for construction"

requirements-completed: [CORE-01, CORE-02, QUAL-01]

# Metrics
duration: 18min
completed: 2026-04-12
---

# Phase 2 Plan 2: VietorisRips and LowerStar Filtrations Summary

**VietorisRips (squared-distance) and LowerStar (max-vertex extension) filtrations implementing FiltrationConcept for point cloud and CAD mesh TDA**

## Performance

- **Duration:** 18 min
- **Started:** 2026-04-12T06:50:00Z
- **Completed:** 2026-04-12T07:08:00Z
- **Tasks:** 3
- **Files modified:** 9

## Accomplishments
- VietorisRips filtration: vertices at t=0, edges with squared Euclidean distance weights
- LowerStar filtration: max-vertex extension for edges/faces on CAD mesh scalar fields
- filtration_handle_impl now properly wraps SimplexTree for query delegation
- All 12 unit tests pass (6 VR + 6 LS)

## Task Commits

1. **Task 1: VietorisRips filtration (CORE-01)** - `dd2d272` (feat)
2. **Task 2: LowerStar filtration (CORE-02)** - `96b7367` (feat)
3. **Task 3: Unit tests for VietorisRips and LowerStar (QUAL-01)** - `b0de213` (test)

## Files Created/Modified

- `include/ctopo/filtration/vietoris_rips.hpp` - VietorisRips template class declaration
- `include/ctopo/filtration/vietoris_rips.ipp` - VietorisRipsImpl and squared_distance implementation
- `include/ctopo/filtration/lower_star.hpp` - LowerStar template class declaration
- `include/ctopo/filtration/lower_star.ipp` - LowerStarImpl and max-vertex extension
- `include/ctopo/handles.ipp` - filtration_handle_impl now holds SimplexTree pointer
- `include/ctopo/ctopo.hpp` - Fixed include order (simplex_tree before handles)
- `tests/test_vietoris_rips.cpp` - 6 TEST_CASEs for VietorisRips
- `tests/test_lower_star.cpp` - 6 TEST_CASEs for LowerStar
- `tests/CMakeLists.txt` - Added test_vietoris_rips and test_lower_star targets

## Decisions Made

- Used squared Euclidean distance (no sqrt) for VietorisRips to avoid precision drift per D-23
- filtration_handle_impl uses non-owning SimplexTree pointer (tree owned by filtration algorithm)
- LowerStar does not satisfy FiltrationConcept directly because compute_filtration requires vertex_values parameter
- LowerStar supports both mesh connectivity (via set_mesh) and complete graph modes

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 2 - Missing Critical] Updated handles.ipp to wrap SimplexTree**
- **Found during:** Task 1 (VietorisRips implementation)
- **Issue:** filtration_handle_impl was a stub with no way to query simplices
- **Fix:** Added SimplexTree<double>* tree_ pointer and set_tree() method, forward queries to tree_
- **Files modified:** include/ctopo/handles.ipp
- **Verification:** VietorisRips and LowerStar compute_filtration return valid handles
- **Committed in:** dd2d272 (Task 1)

**2. [Rule 1 - Bug] Fixed lower_star_filtration helper referencing member incorrectly**
- **Found during:** Task 2 (LowerStar implementation)
- **Issue:** lower_star_filtration used vertex_values_[v] instead of parameter vertex_values[v]
- **Fix:** Corrected to use the vertex_values function parameter
- **Files modified:** include/ctopo/filtration/lower_star.ipp
- **Verification:** Compilation succeeds, tests pass
- **Committed in:** 96b7367 (Task 2)

**3. [Rule 3 - Blocking] Fixed include order for circular dependency**
- **Found during:** Task 1 (verification)
- **Issue:** handles.ipp forward-declares SimplexTree but uses it before full definition
- **Fix:** Reordered includes in vietoris_rips.hpp: simplex_tree.hpp before handles.hpp; fixed ctopo.hpp
- **Files modified:** include/ctopo/filtration/vietoris_rips.hpp, include/ctopo/ctopo.hpp
- **Verification:** g++ -std=c++20 -fsyntax-only passes for all filtration headers
- **Committed in:** dd2d272 (Task 1)

**4. [Rule 1 - Bug] Fixed floating-point precision in triangle test**
- **Found during:** Task 3 (verification)
- **Issue:** 0.5^2 + 0.866^2 != 1.0 exactly due to floating-point representation
- **Fix:** Changed to 3-4-5 right triangle with exact integer squared distances (9, 16, 25)
- **Files modified:** tests/test_vietoris_rips.cpp
- **Verification:** All 6 VietorisRips tests pass
- **Committed in:** b0de213 (Task 3)

---

**Total deviations:** 4 auto-fixed (2 missing critical/bug, 2 blocking)
**Impact on plan:** All auto-fixes necessary for correctness and compilation. No scope change.

## Issues Encountered
- LowerStar cannot satisfy FiltrationConcept directly due to vertex_values parameter requirement; documented in header with explanation comment
- Catch2 tests require CMake test discovery regeneration when test files change (resolved by clean rebuild)

## Threat Flags

| Flag | File | Description |
|------|------|-------------|
| None | - | No new threat surface introduced |

## Next Phase Readiness
- VietorisRips and LowerStar filtrations compile and pass unit tests
- filtration_handle properly delegates to SimplexTree for queries
- Ready for Phase 2 Plan 3: PHEngineRipser homology engine implementation
- Threat model T-02-03 (VR squared distance) and T-02-04 (LowerStar validation) properly addressed

---
*Phase: 02-core-algorithm-correctness-first*
*Completed: 2026-04-12*

## Self-Check: PASSED

All files and commits verified:
- SUMMARY.md exists
- VietorisRips filtration: vietoris_rips.hpp, vietoris_rips.ipp
- LowerStar filtration: lower_star.hpp, lower_star.ipp
- Unit tests: test_vietoris_rips.cpp, test_lower_star.cpp
- Commits: dd2d272, 96b7367, b0de213 all found