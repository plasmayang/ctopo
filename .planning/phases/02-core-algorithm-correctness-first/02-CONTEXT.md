# Phase 2: Core Algorithm — Context

**Gathered:** 2026-04-12 (auto mode)
**Status:** Ready for planning

<domain>
## Phase Boundary

Implement one complete, validated filtration-to-diagram path: VietorisRips/LowerStar filtration, SimplexTree, sparse BoundaryMatrix, PHEngineRipser, and PersistenceDiagram output. Results must match Ripser output within ε < 1e-6. This is correctness-first — no optimization until correctness is proven.

</domain>

<decisions>
## Implementation Decisions

### Filtration Strategy
- **D-10:** VietorisRips as primary filtration (distance-based, point cloud data)
- **D-11:** Lower-star filtration for CAD mesh data (geometrically meaningful)
- Both implement `FiltrationConcept` from Phase 1

### SimplexTree Structure
- **D-12:** Vertex-edge-face representation with indexed access
- **D-13:** Store filtration values alongside simplex data
- **D-14:** Support for efficient k-simplex iteration

### Boundary Matrix
- **D-15:** CSR-style sparse storage (PHAT-inspired)
- **D-16:** Clearing optimization (zapping) for 0D/1D efficiency
- **D-17:** Must avoid O(n²) dense explosion

### Homology Engine
- **D-18:** PHEngineRipser as primary (0D/1D optimized, sparse reduction)
- **D-19:** Validation against Ripser benchmark required before any optimization
- **D-20:** PersistenceDiagram output: birth-death pairs + dimension metadata

### Memory
- **D-21:** Use `std::pmr::monotonic_buffer_resource` for construction-phase
- **D-22:** Default memory resource from Phase 1 (`synchronized_pool_resource`)

### Correctness Criteria
- **D-23:** Numerical tolerance: epsilon < 1e-6 vs Ripser output
- **D-24:** Unit tests with known inputs (ripser-test-data style)

### Claude's Discretion
- Exact matrix reduction algorithm细节 (chunked vs heap)
- SimplexTree node structure layout
- Filtration value computation exactness

</decisions>

<canonical_refs>
## Canonical References

**Downstream agents MUST read these before planning or implementing.**

### Research outputs (this project)
- `.planning/research/STACK.md` — C++20 stdlib-only stack
- `.planning/research/ARCHITECTURE.md` — PH pipeline pattern
- `.planning/research/PITFALLS.md` — Clearing optimization, sparse structures
- `.planning/REQUIREMENTS.md` — CORE-01 through CORE-07, QUAL-01, QUAL-02

### External
- Ripser GitHub (github.com/Ripser/ripser) — clearing optimization reference
- PHAT library — boundary matrix data structures

</canonical_refs>

<codebase_context>
## Existing Code Insights

### Reusable from Phase 1
- `ctopo::v1::FiltrationConcept`, `ctopo::v1::HomologyEngineConcept` (concepts.hpp)
- `ctopo::v1::filtration_handle`, `ctopo::v1::diagram_handle` (handles.hpp)
- `std::pmr` memory infrastructure (memory.hpp)

### Established Patterns
- Versioned namespace `ctopo::v1`
- Pimpl via `.ipp` inclusion
- Header-only organization

</codebase_context>

<specifics>
## Specific Ideas

- Runtime 决策 model: multiple engines available, but Phase 2 is Ripser-first
- Phase 3 will add dispatch; Phase 2 just makes Ripser work correctly

</specifics>

<deferred>
## Deferred Ideas

- Alternative homology engines (PHEngineMatrix, PHEngineMorse) — Phase 4
- Runtime algorithm selection — Phase 3
- Cubical/Cech filtrations — Phase 4

---

*Phase: 02-core-algorithm*
*Context gathered: 2026-04-12*
