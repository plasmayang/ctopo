---
phase: 02-core-algorithm-correctness-first
status: ready
created: 2026-04-12
---

# Phase 2: Validation Strategy

## Test Framework

- Framework: Catch2 (established in Phase 1)
- Config: tests/CMakeLists.txt
- Quick run: `ctest -R <test_name> --output-on-failure`
- Full suite: `ctest --output-on-failure`

## Requirement → Test Map

| Req ID | Behavior | Test | Command |
|--------|----------|------|---------|
| CORE-01 | VR filtration correct | test_vietoris_rips | `ctest -R test_vietoris_rips` |
| CORE-02 | Lower-star meaningful | test_lower_star | `ctest -R test_lower_star` |
| CORE-03 | SimplexTree correct | test_simplex_tree | `ctest -R test_simplex_tree` |
| CORE-04 | BoundaryMatrix sparse | test_boundary_matrix | `ctest -R test_boundary_matrix` |
| CORE-05 | PHEngineRipser correct | test_ph_ripser | `ctest -R test_ph_ripser` |
| CORE-06 | PersistenceDiagram output | test_persistence_diagram | `ctest -R test_persistence_diagram` |
| CORE-07 | Ripser ε < 1e-6 | test_ripser_validation | `ctest -R test_ripser_validation` |
| QUAL-01 | Unit tests pass | all | `ctest` |
| QUAL-02 | Zero leaks (asan) | all | `cmake -DCMAKE_BUILD_TYPE=Debug -fsanitize=address` |

## Wave Gates

- **Wave 1 (02-01):** SimplexTree + BoundaryMatrix → test_simplex_tree, test_boundary_matrix
- **Wave 2 (02-02):** VietorisRips + LowerStar → test_vietoris_rips, test_lower_star
- **Wave 3 (02-03):** PHEngineRipser + validation → test_ph_ripser, test_persistence_diagram, test_ripser_validation

## Phase Gate

All tests pass + Ripser validation within ε < 1e-6
