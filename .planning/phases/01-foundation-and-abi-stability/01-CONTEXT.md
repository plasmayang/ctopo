# Phase 1: Foundation and ABI Stability - Context

**Gathered:** 2026-04-12 (auto mode)
**Status:** Ready for planning

<domain>
## Phase Boundary

Establish the ABI-stable foundation for ctopo: header-only C++20 TDA library with versioned namespace, opaque handles, CMake INTERFACE library, std::pmr memory infrastructure, and OCCT adapter skeleton. This phase delivers the integration boundary that all subsequent phases build upon. No algorithm implementation here — only the stable platform.

</domain>

<decisions>
## Implementation Decisions

### Namespace Structure
- **D-01:** Versioned namespace `ctopo::v1` with inline namespace alias `ctopo` for ergonomic use
- Outer namespace `ctopo` contains the public API; `ctopo::v1` contains implementation details
- All public symbols at `ctopo` level; internal symbols at `ctopo::v1::detail`

### Opaque Handle Design
- **D-02:** Handles are thin wrappers around `std::unique_ptr<impl_type>` where impl_type is forward-declared
- No raw indices exposed in public API; handles are copyable but not comparable (opaque semantics)
- Handle types named `*_handle` suffix (e.g., `filtration_handle`, `diagram_handle`)

### ABI Boundary
- **D-03:** Pimpl pattern for all externally-visible classes; implementation in separate `.ipp` header included at end of declaration
- Versioned inline namespace on all template instantiations that cross DSO boundary
- No inline static locals in headers (ODR violation risk across DSO)

### Memory Resource Configuration
- **D-04:** Default memory resource is `std::pmr::synchronized_pool_resource` with fallback to `std::pmr::new_delete_resource`
- All public APIs accept optional `std::pmr::memory_resource*` parameter (nullptr = default)
- Phase 2 onwards use `std::pmr::monotonic_buffer_resource` for construction-phase allocations

### CMake Configuration
- **D-05:** CMake INTERFACE library (`ctopo::ctopo`) with `find_package()` and `add_subdirectory()` support
- Generator expressions for header usage (`$<BUILD_INTERFACE>`, `$<INSTALL_INTERFACE>`)
- No CMake options for algorithmic features (those are runtime决策, not compile-time)

### OCCT Adapter Scope
- **D-06:** OCCT adapter is header-only integration layer, not a dependency — OCCT types are forward-declared or excluded via `#ifdef`
- Adapter lives in `ctopo::v1::kernel::occt` namespace
- Default to empty implementation if OCCT headers not present (compile-time detection)

### Concept Definitions
- **D-07:** `FiltrationConcept` requires: `compute_filtration(points) -> filtration_handle`, `get_simplex_count()`, `get_filtration_value(simplex_id)`
- **D-08:** `HomologyEngineConcept` requires: `compute_homology(filtration) -> diagram_handle`, `get_persistence_pairs()`
- **D-09:** `DispatchPolicyConcept` requires: `select_engine(input_characteristics) -> engine_type`, `get_engine_name()`

### Claude's Discretion
- Exact Pimpl implementation details (whether to use `std::unique_ptr` or `std::shared_ptr`)
- Header organization (whether to split into multiple headers per concept or one monolithic header)
- Documentation style and Doxygen vs standard comment format

</decisions>

<canonical_refs>
## Canonical References

**Downstream agents MUST read these before planning or implementing.**

### Research outputs (this project)
- `.planning/research/STACK.md` — C++20 standard library choices, std::pmr, std::jthread
- `.planning/research/ARCHITECTURE.md` — Component hierarchy, pipeline pattern, build order
- `.planning/research/PITFALLS.md` — ABI violation via templates, opaque handle design
- `.planning/REQUIREMENTS.md` — FOUND-01 through FOUND-07, OCCT-03, QUAL-03

### External (standard/library docs)
- `https://en.cppreference.com/w/cpp/memory/memory_resource` — std::pmr specification
- `https://en.cppreference.com/w/cpp/language/namespace` — Versioned namespaces
- `https://cmake.org/cmake/help/latest/guide/importing-exporting/index.html` — INTERFACE library patterns

</canonical_refs>

<codebase_context>
## Existing Code Insights

### Reusable Assets
- This is a greenfield project — no existing code to reuse
- OCCT integration will leverage OCCT's own TopoDS_Shape hierarchy

### Established Patterns
- N/A — foundation phase establishes the patterns

### Integration Points
- All subsequent phases (2-5) integrate through the concepts and handles defined here
- Phase 2 (Core Algorithm) implements FiltrationConcept and HomologyEngineConcept
- Phase 3 (Runtime Dispatch) implements DispatchPolicyConcept

</codebase_context>

<specifics>
## Specific Ideas

- Runtime 决策模型 not compile-time binding — this is the core philosophy carried through all phases
- OCCT adapter should be isolated to `kernel/` subdirectory to maintain header-only promise
- "博采众长" philosophy: multiple algorithm implementations available, dispatch selects best per-problem

</specifics>

<deferred>
## Deferred Ideas

None — Phase 1 scope is focused on foundation only.

</deferred>

---

*Phase: 01-foundation*
*Context gathered: 2026-04-12*
