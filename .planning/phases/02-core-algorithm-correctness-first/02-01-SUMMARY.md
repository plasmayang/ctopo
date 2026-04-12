---
phase: "02-core-algorithm-correctness-first"
plan: "01"
subsystem: storage
tags: [c++20, simplex-tree, boundary-matrix, csr-sparse, pimpl, catch2]

# Dependency graph
requires:
  - phase: "01-foundation-and-abi-stability"
    provides: "ctopo::v1 namespace, Point3d, simplex_id_t, FiltrationConcept, handles, memory infrastructure"
provides:
  - "SimplexTree<T> pimpl class with indexed vertex/edge/face storage"
  - "BoundaryMatrix<T> CSR-sparse boundary matrix with clearing optimization"
  - "Unit tests for SimplexTree and BoundaryMatrix"
affects: [phase-02-core-algorithm-correctness-first]

# Tech tracking
tech-stack:
  added: [Catch2 v3.4.0]
  patterns: [pimpl idiom via .ipp inclusion, template-based storage classes, CSR sparse representation]

key-files:
  created:
    - include/ctopo/storage/simplex_tree.hpp
    - include/ctopo/storage/simplex_tree.ipp
    - include/ctopo/storage/boundary_matrix.hpp
    - include/ctopo/storage/boundary_matrix.ipp
    - tests/test_simplex_tree.cpp
    - tests/test_boundary_matrix.cpp
  modified:
    - tests/CMakeLists.txt
    - tests/test_concepts.cpp
    - tests/test_handles.cpp
    - tests/test_memory.cpp

key-decisions:
  - "D-12/D-13/D-14: SimplexTree stores indexed vertex-edge-face with filtration values per simplex"
  - "D-15: BoundaryMatrix uses CSR-style sparse storage avoiding O(n^2) dense explosion"
  - "D-16: BoundaryMatrix implements zap_row clearing optimization for 0D/1D efficiency"
  - "SimplexTreeImpl and BoundaryMatrixImpl are templates to support float/double"

patterns-established:
  - "Pattern: Pimpl with template specialization for storage classes"
  - "Pattern: CSR sparse storage with columns_ vector of (row, value) pairs"

requirements-completed: [CORE-03, CORE-04, QUAL-01]

# Metrics
duration: 28min
completed: 2026-04-12
---

# Phase 2 Plan 1: SimplexTree and BoundaryMatrix Storage Summary

**SimplexTree indexed simplicial complex storage and BoundaryMatrix CSR-sparse boundary representation for TDA pipeline**

## Performance

- **Duration:** 28 min
- **Started:** 2026-04-12T06:33:47Z
- **Completed:** 2026-04-12T07:02:00Z
- **Tasks:** 3
- **Files modified:** 11

## Accomplishments
- SimplexTree<T> pimpl class with indexed vertex/edge/face storage and by_dimension indexing
- BoundaryMatrix<T> CSR-sparse boundary matrix with clearing optimization (zap_row)
- Unit tests for both: 7 SimplexTree test cases, 6 BoundaryMatrix test cases
- All tests pass under ASAN with zero leaks

## Task Commits

1. **Task 1: SimplexTree storage structure (CORE-03)** - `822b0ff` (feat)
2. **Task 2: BoundaryMatrix CSR sparse structure (CORE-04)** - `da8177b` (feat)
3. **Task 3: Unit tests for SimplexTree and BoundaryMatrix (QUAL-01)** - `4f88b25` (feat)

## Files Created/Modified

- `include/ctopo/storage/simplex_tree.hpp` - SimplexTree<T> pimpl class declaration
- `include/ctopo/storage/simplex_tree.ipp` - SimplexTreeImpl struct and method implementations
- `include/ctopo/storage/boundary_matrix.hpp` - BoundaryMatrix<T> pimpl class declaration
- `include/ctopo/storage/boundary_matrix.ipp` - BoundaryMatrixImpl<T> struct and method implementations
- `tests/test_simplex_tree.cpp` - 7 TEST_CASEs for SimplexTree
- `tests/test_boundary_matrix.cpp` - 6 TEST_CASEs for BoundaryMatrix
- `tests/CMakeLists.txt` - Added test_simplex_tree and test_boundary_matrix targets

## Decisions Made

- SimplexTree uses flat simplices_ vector with by_dimension_ index for O(1) dimension iteration
- BoundaryMatrix stores SimplexTree<T>* non-owning pointer; caller owns the tree
- CSR storage: columns_ vector of vectors, each column sorted by row ascending
- Clearing optimization: zap_row removes all entries with given row from all columns

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Added missing `<algorithm>` include to simplex_tree.ipp**
- **Found during:** Task 1 (verification)
- **Issue:** std::sort and std::unique not found without include
- **Fix:** Added `#include <algorithm>` at top of simplex_tree.ipp
- **Files modified:** include/ctopo/storage/simplex_tree.ipp
- **Verification:** g++ -std=c++20 -fsyntax-only passes
- **Committed in:** 822b0ff (Task 1)

**2. [Rule 3 - Blocking] Fixed template parameter mismatch in BoundaryMatrix**
- **Found during:** Task 2 (verification)
- **Issue:** BoundaryMatrixImpl forward declaration used different template param than definition
- **Fix:** Made BoundaryMatrixImpl a proper template struct with matching T parameter
- **Files modified:** include/ctopo/storage/boundary_matrix.hpp, boundary_matrix.ipp
- **Verification:** g++ -std=c++20 -fsyntax-only passes
- **Committed in:** da8177b (Task 2)

**3. [Rule 3 - Blocking] Added missing memory.hpp include to boundary_matrix.hpp**
- **Found during:** Task 2 (verification)
- **Issue:** ctopo::v1::default_memory_resource() not visible without memory.hpp include
- **Fix:** Added `#include "ctopo/memory.hpp"` to boundary_matrix.hpp
- **Files modified:** include/ctopo/storage/boundary_matrix.hpp
- **Verification:** g++ -std=c++20 -fsyntax-only passes
- **Committed in:** da8177b (Task 2)

**4. [Rule 3 - Blocking] Fixed Catch2 v3.4.0 compatibility issues**
- **Found during:** Task 3 (verification)
- **Issue:** Catch2 v3 uses catch_all.hpp not catch.hpp, and requires Catch2WithMain target
- **Fix:** Changed all includes from catch2/catch.hpp to catch2/catch_all.hpp, linked against Catch2::Catch2WithMain
- **Files modified:** tests/test_simplex_tree.cpp, test_boundary_matrix.cpp, test_concepts.cpp, test_handles.cpp, test_memory.cpp, CMakeLists.txt
- **Verification:** Both test executables build and run successfully
- **Committed in:** 4f88b25 (Task 3)

**5. [Rule 1 - Bug] Fixed std::span initialization in test_boundary_matrix.cpp**
- **Found during:** Task 3 (verification)
- **Issue:** std::span cannot be constructed from brace-enclosed initializer list
- **Fix:** Changed to use std::vector<std::pair<...>> as intermediate
- **Files modified:** tests/test_boundary_matrix.cpp
- **Verification:** test_boundary_matrix builds and all 6 test cases pass
- **Committed in:** 4f88b25 (Task 3)

**6. [Rule 1 - Bug] Fixed test_simplex_tree bug - missing vertex in get_filtration_value test**
- **Found during:** Task 3 (verification)
- **Issue:** Test called add_edge(0, 1, 2.3) but only added one vertex, causing out_of_range
- **Fix:** Added second vertex with Point3d{1, 0, 0}, 0.8
- **Files modified:** tests/test_simplex_tree.cpp
- **Verification:** All 7 test cases pass
- **Committed in:** 4f88b25 (Task 3)

**7. [Rule 1 - Bug] Fixed Catch2 v3 || operator restriction in assertions**
- **Found during:** Task 3 (verification)
- **Issue:** Catch2 v3 static_assert fails on operator|| inside REQUIRE()
- **Fix:** Extracted boolean logic to separate bool variables before REQUIRE()
- **Files modified:** tests/test_simplex_tree.cpp
- **Verification:** test_simplex_tree builds and all 7 test cases pass
- **Committed in:** 4f88b25 (Task 3)

---

**Total deviations:** 7 auto-fixed (all blocking/bug)
**Impact on plan:** All auto-fixes necessary for compilation and correctness. No scope change.

## Issues Encountered
- None beyond the auto-fixed issues listed above

## Next Phase Readiness
- SimplexTree and BoundaryMatrix compile under C++20 and pass unit tests
- Storage infrastructure ready for Phase 2 persistent homology engine implementation
- Threat model T-02-01 (CSR sparse storage) and T-02-02 (monotonic_buffer_resource) properly mitigated

---
*Phase: 02-core-algorithm-correctness-first*
*Completed: 2026-04-12*
