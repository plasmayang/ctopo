# Phase 2: Core Algorithm - Research

**Researched:** 2026-04-12
**Domain:** TDA Persistent Homology - Core Algorithm Implementation
**Confidence:** MEDIUM

## Summary

Phase 2 implements one complete, validated filtration-to-diagram path: VietorisRips/LowerStar filtration, SimplexTree, sparse BoundaryMatrix, PHEngineRipser, and PersistenceDiagram output. This is correctness-first - no optimization until output matches Ripser within epsilon < 1e-6.

**Primary recommendation:** Build the pipeline in order: SimplexTree (storage) -> BoundaryMatrix (data) -> Filtration (generation) -> PHEngineRipser (computation) -> PersistenceDiagram (output). Validate each stage against Ripser before proceeding.

## User Constraints (from CONTEXT.md)

### Locked Decisions

- VietorisRips as primary filtration (D-10)
- Lower-star filtration for CAD mesh data (D-11)
- Both implement `FiltrationConcept` from Phase 1
- Vertex-edge-face representation with indexed access for SimplexTree (D-12)
- Store filtration values alongside simplex data (D-13)
- CSR-style sparse storage for BoundaryMatrix (PHAT-inspired) (D-15)
- Clearing optimization (zapping) for 0D/1D efficiency (D-16)
- PHEngineRipser as primary engine (0D/1D optimized, sparse reduction) (D-18)
- Validation against Ripser benchmark required before any optimization (D-19)
- Use `std::pmr::monotonic_buffer_resource` for construction-phase (D-21)
- Default memory resource from Phase 1 (`synchronized_pool_resource`) (D-22)
- Numerical tolerance: epsilon < 1e-6 vs Ripser output (D-23)

### Claude's Discretion

- Exact matrix reduction algorithm details (chunked vs heap)
- SimplexTree node structure layout
- Filtration value computation exactness

### Deferred Ideas (OUT OF SCOPE)

- Alternative homology engines (PHEngineMatrix, PHEngineMorse) - Phase 4
- Runtime algorithm selection - Phase 3
- Cubical/Cech filtrations - Phase 4

## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| CORE-01 | VietorisRips filtration (distance-based, point cloud) | Standard VR construction, squared distance to avoid sqrt |
| CORE-02 | Lower-star filtration (CAD mesh, geometrically meaningful) | Lower-star: simplex enters at max vertex value |
| CORE-03 | SimplexTree data structure (indexed simplicial complex) | ARCHITECTURE.md storage layer; vector + hash for edges |
| CORE-04 | BoundaryMatrix sparse (CSR-style, no O(n^2)) | PHAT-inspired brick/CSR; each d-simplex has (d+1) boundaries |
| CORE-05 | PHEngineRipser (0D/1D optimized, sparse reduction) | Ripser clearing optimization; union-find for H0 |
| CORE-06 | PersistenceDiagram output (birth-death + dimension) | ARCHITECTURE.md: `std::vector<std::pair<double, double>>` + metadata |
| CORE-07 | Ripser consistency validation (epsilon < 1e-6) | PITFALLS.md: clearing optimization, numerical precision |
| QUAL-01 | Unit tests for core algorithm correctness | Test with known inputs (circle = 1 H1 pair) |
| QUAL-02 | Memory leak detection (asan/msan) | std::pmr memory management; sanitizer configs |

## Standard Stack

### Core

| Library | Version | Purpose | Why Standard |
|---------|---------|---------|--------------|
| C++20 stdlib | C++20 | All algorithms | Zero-dependency; concepts, ranges, pmr |
| Ripser reference | upstream | Algorithm validation | 354 stars, actively maintained, sparse reduction |

### Supporting

| Library | Purpose | When to Use |
|---------|---------|-------------|
| std::pmr::monotonic_buffer_resource | Construction-phase allocations | Filtration building, SimplexTree growth |
| std::pmr::synchronized_pool_resource | Default memory resource | Phase 1 established, use for public APIs |

**Installation:** No external packages - header-only C++20 implementation

## Architecture Patterns

### Recommended Project Structure

```
ctopo/
├── ctopo.hpp
├── ctopo/
│   ├── core/
│   │   ├── concepts.hpp         # FiltrationConcept, HomologyEngineConcept (Phase 1)
│   │   ├── types.hpp            # Phase 1 established
│   │   └── handles.hpp          # Phase 1 established
│   ├── filtration/
│   │   ├── filtration.hpp       # Base interface
│   │   ├── vietoris_rips.hpp     # CORE-01
│   │   └── lower_star.hpp        # CORE-02
│   ├── storage/
│   │   ├── simplex_tree.hpp     # CORE-03
│   │   ├── boundary_matrix.hpp  # CORE-04
│   │   └── persistence_diagram.hpp # CORE-06
│   └── homology/
│       ├── homology_engine.hpp   # Base interface
│       └── ph_ripser.hpp         # CORE-05
```

### Pattern 1: SimplexTree with Filtration Values

**What:** Indexed simplicial complex storing simplex + filtration value together
**When to use:** All filtration output; basis for boundary matrix construction

```cpp
// Each simplex stores: vertices[], dimension, filtration_value
// Access pattern: iterate by dimension, lookup by filtration value
template<std::floating_point T>
class SimplexTree {
    struct Simplex {
        std::vector<uint32_t> vertices;
        uint8_t dimension;
        T filtration_value;
    };
    std::vector<Simplex> simplices_;  // indexed storage
    std::vector<std::vector<uint32_t>> by_dimension_;  // dimension index
};
```

### Pattern 2: CSR-Style Sparse BoundaryMatrix

**What:** Compressed row storage with filtration-sorted columns
**Why:** Each d-simplex has only (d+1) boundaries; O(n) storage instead of O(n^2)

```
Column j: sorted by filtration value (ascending)
Entry: (row_index, value) pairs where value is +1 or -1 (over F2 = 1)
```

### Pattern 3: Clearing Optimization (Zapping)

**What:** When a column is fully reduced (pivot found), zero out the pivot row in prior columns
**Why:** Ripser's key optimization; dramatically reduces memory and computation for 0D/1D
**Reference:** Ripser GitHub - clearing optimization specifically for Rips complexes

### Pattern 4: Union-Find for H0 (0D PH)

**What:** O(n alpha(n)) connected components via Kruskal's algorithm
**Why:** H0 = MST = connected components; no matrix reduction needed
**Implementation:** Path compression + union by rank

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Sparse matrix | Custom dense 2D array | CSR-style PHAT brick | O(n^2) memory explosion; PHAT proven |
| H0 computation | Matrix reduction | Union-find | O(n) vs O(n^2); well-known algorithm |
| Numerical comparison | Direct double == | Epsilon comparison with tolerance propagation | Floating-point accumulation errors |
| Matrix reduction | Naive Gaussian elimination | Ripser-style sparse reduction with clearing | Cleared columns skip redundant operations |

## Common Pitfalls

### Pitfall 1: Incorrect Persistence Pair Ordering

**What goes wrong:** Birth/death values swapped or pairs missing
**How to avoid:** Validate against Ripser on known cases (circle -> 1 H1 pair, empty -> 0 pairs)
**Phase check:** CORE-07 (epsilon < 1e-6 validation)

### Pitfall 2: Dense Boundary Matrix O(n^2) Explosion

**What goes wrong:** Memory OOM at 10K+ simplices
**How to avoid:** CSR sparse from day one; each d-simplex has only (d+1) entries
**Phase check:** CORE-04 (sparse verification)

### Pitfall 3: Numerical Precision Drift

**What goes wrong:** Results differ from Ripser by > 1e-6
**How to avoid:** Use squared distances to avoid sqrt; epsilon comparisons; validate incrementally
**Phase check:** CORE-07

### Pitfall 4: Clearing Optimization Incorrect Implementation

**What goes wrong:** Column invalidation breaks reduction; incorrect pairs produced
**How to avoid:** Clear pivot row only AFTER column fully reduced; track pivot indices
**Reference:** Ripser clearing optimization precisely

## Code Examples

### VietorisRips Filtration Value Computation

```cpp
// Filtration value = edge weight = squared Euclidean distance (avoid sqrt)
// For simplex with vertices {v0, v1, ...}, VR filtration = max edge weight in simplex
template<std::floating_point T>
T vietoris_rips_filtration(const std::vector<uint32_t>& vertices,
                              const std::vector<std::array<T, 3>>& points) {
    T max_edge_sq = 0;
    for (size_t i = 0; i < vertices.size(); ++i) {
        for (size_t j = i + 1; j < vertices.size(); ++j) {
            auto d2 = squared_distance(points[vertices[i]], points[vertices[j]]);
            max_edge_sq = std::max(max_edge_sq, d2);
        }
    }
    return max_edge_sq;  // squared distance - avoid sqrt for precision
}
```

### Lower-Star Filtration Value Computation

```cpp
// Lower-star: simplex enters when highest-vertex scalar value is reached
// For CAD mesh with vertex scalar field f(v)
template<std::floating_point T>
T lower_star_filtration(const std::vector<uint32_t>& vertices,
                        const std::vector<T>& vertex_values) {
    T max_vertex_value = 0;
    for (auto v : vertices) {
        max_vertex_value = std::max(max_vertex_value, vertex_values[v]);
    }
    return max_vertex_value;
}
```

### PHEngineRipser Pseudocode (from Ripser reference)

```
1. Build SimplexTree with filtration values
2. Compute BoundaryMatrix (CSR sparse)
3. For each column (sorted by filtration):
   a. Reduce column using previous columns
   b. If pivot found and column is positive: store pair (birth, death)
   c. If clearing enabled: zap pivot row in prior columns
4. Return PersistenceDiagram
```

## Runtime State Inventory

> This is a greenfield implementation - no runtime state to migrate.

| Category | Items Found | Action Required |
|----------|-------------|------------------|
| Stored data | None - greenfield | None |
| Live service config | None | None |
| OS-registered state | None | None |
| Secrets/env vars | None | None |
| Build artifacts | None | None |

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|------------|-----------|---------|----------|
| C++20 compiler | All code | System-provided | GCC 10+, Clang 10+, MSVC 2019 16.6+ | Verify at build time |
| std::pmr | Memory infrastructure | C++17/20 | Universal | None needed |
| CMake 3.21+ | Build system | System-provided | 3.14+ min | Use FetchContent 3.14 |

**Missing dependencies with no fallback:** None - all requirements satisfied by C++20 standard library

## Validation Architecture

### Test Framework

| Property | Value |
|----------|-------|
| Framework | {doctest or gtest} - to be selected |
| Config file | `tests/CMakeLists.txt` |
| Quick run command | `ctest -R <test_name> --output-on-failure` |
| Full suite command | `ctest --output-on-failure` |

### Phase Requirements -> Test Map

| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|--------------|
| CORE-01 | VR filtration computes correct birth values | unit | `ctest -R test_vietoris_rips` | Wave 0 |
| CORE-02 | Lower-star produces geometrically meaningful results | unit | `ctest -R test_lower_star` | Wave 0 |
| CORE-03 | SimplexTree correctly represents simplicial complex | unit | `ctest -R test_simplex_tree` | Wave 0 |
| CORE-04 | BoundaryMatrix sparse (no O(n^2) explosion) | unit + memory | `ctest -R test_boundary_matrix` | Wave 0 |
| CORE-05 | PHEngineRipser matches Ripser within epsilon < 1e-6 | integration | `ctest -R test_ph_ripser` | Wave 0 |
| CORE-06 | PersistenceDiagram with birth-death + dimension | unit | `ctest -R test_persistence_diagram` | Wave 0 |
| CORE-07 | Ripser output consistency validation | integration | `ctest -R test_ripser_validation` | Wave 0 |
| QUAL-01 | Unit tests pass | unit | `ctest -R "^test_"` | Wave 0 |
| QUAL-02 | Zero sanitizer leaks | sanitizers | `cmake -DCMAKE_BUILD_TYPE=Debug -fsanitize=address` | Wave 0 |

### Sampling Rate

- **Per task commit:** Run affected test subset
- **Per wave merge:** Full suite (`ctest`)
- **Phase gate:** Full suite green before `/gsd-verify-work`

### Wave 0 Gaps

- [ ] `tests/test_vietoris_rips.cpp` - CORE-01
- [ ] `tests/test_lower_star.cpp` - CORE-02
- [ ] `tests/test_simplex_tree.cpp` - CORE-03
- [ ] `tests/test_boundary_matrix.cpp` - CORE-04
- [ ] `tests/test_ph_ripser.cpp` - CORE-05
- [ ] `tests/test_persistence_diagram.cpp` - CORE-06
- [ ] `tests/test_ripser_validation.cpp` - CORE-07 (use Ripser test data)
- [ ] `tests/CMakeLists.txt` - test configuration
- [ ] `tests/CMakePresets.json` - reproducible test environment

## Security Domain

> Omit security section - Phase 2 is purely computational algorithm implementation with no external input processing, network operations, or user data handling. All inputs are trusted point cloud/mesh data passed by the calling CAx kernel.

## Sources

### Primary (HIGH confidence)

- Ripser GitHub (https://github.com/Ripser/ripser) - clearing optimization, sparse reduction algorithm
- PHAT library (referenced by DIPHA) - boundary matrix data structures
- PITFALLS.md - clearing optimization pitfalls, numerical precision concerns

### Secondary (MEDIUM confidence)

- ARCHITECTURE.md - SimplexTree, BoundaryMatrix, PersistenceDiagram patterns
- STACK.md - C++20 stdlib-only approach

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | Ripser clearing optimization is the correct reference for 0D/1D sparse reduction | CORE-05 | Alternative matrix reduction could be correct but slower |
| A2 | CSR-style sparse boundary matrix is sufficient for 0D/1D PH | CORE-04 | May need PHAT's brick optimization for higher dimensions later |
| A3 | Squared distance avoids sqrt and provides sufficient precision | CORE-01, CORE-02 | Numerical precision edge cases may require sqrt with tolerance |

## Open Questions

1. **Ripser test data format:** What specific test inputs should we use for CORE-07 validation?
   - Recommendation: Use Ripser's built-in test cases (sphere, torus samples) as ground truth

2. **CMake test framework selection:** doctest vs gtest?
   - Recommendation: doctest (header-only, lighter) vs gtest (more established)
   - Decision needed before Wave 0

3. **SimplexTree iteration efficiency:** vector of vectors vs flat vector with dimension offsets?
   - Recommendation: vector of vectors for simplicity; optimize later if profiling shows bottleneck

## Confidence Assessment

| Area | Level | Reason |
|------|-------|--------|
| Standard Stack | HIGH | C++20 stdlib-only, Ripser reference verified |
| Architecture | HIGH | Patterns from ARCHITECTURE.md, consistent with Phase 1 |
| Pitfalls | MEDIUM | Based on PITFALLS.md research; some inferred |
| Validation | MEDIUM | Test framework approach clear; specific test data TBD |

## Research Complete

**Phase:** 2 - Core Algorithm Correctness First
**Confidence:** MEDIUM

### Key Findings

1. **Pipeline order matters:** SimplexTree (storage) -> BoundaryMatrix (data) -> Filtration (generation) -> PHEngineRipser (computation) -> PersistenceDiagram (output)
2. **Clearing optimization is critical:** Ripser's key innovation - must implement correctly to avoid O(n^2) behavior
3. **Union-find for H0:** H0 is MST, not matrix reduction - major efficiency gain
4. **Squared distances for precision:** Avoid sqrt in filtration computation to minimize numerical drift
5. **Ripser validation is mandatory:** Every stage must be validated against Ripser before proceeding

### File Created

`.planning/phases/02-core-algorithm-correctness-first/02-RESEARCH.md`

### Ready for Planning

Research complete. Planner can now create PLAN.md files.
