---
phase: "01-foundation-and-abi-stability"
plan: "01"
subsystem: foundation
tags: [c++20, header-only, concepts, opaque-handles, pmr, abi-stability]

# Dependency graph
requires: []
provides:
  - "C++20 concepts: FiltrationConcept, HomologyEngineConcept, DispatchPolicyConcept"
  - "Opaque handle wrappers: filtration_handle, diagram_handle (unique_ptr<Impl> pattern)"
  - "Versioned namespace ctopo::v1 with inline alias ctopo"
  - "std::pmr memory infrastructure: default_memory_resource(), tda_memory_pool, construction_memory"
  - "detail::pimpl<Impl> RAII wrapper for Pimpl pattern"
  - "Master include ctopo/ctopo.hpp aggregating all headers"
affects: [phase-02-core-algorithm, phase-03-runtime-dispatch]

# Tech tracking
tech-stack:
  added: [C++20 standard library (concepts, ranges, std::pmr)]
  patterns: [versioned namespace, opaque handles, pimpl idiom, optional memory_resource parameter]

key-files:
  created:
    - include/ctopo/types.hpp
    - include/ctopo/concepts.hpp
    - include/ctopo/handles.hpp
    - include/ctopo/handles.ipp
    - include/ctopo/memory.hpp
    - include/ctopo/detail/pimpl.hpp
    - include/ctopo/ctopo.hpp
  modified: []

key-decisions:
  - "D-01: inline namespace v1 transparent alias for ctopo namespace"
  - "D-02: handles wrap unique_ptr<Impl>, copyable but not comparable (opaque)"
  - "D-03: .ipp inclusion pattern for Pimpl implementation, no static locals in inline functions"
  - "D-04: synchronized_pool_resource with new_delete_resource fallback as default memory"

patterns-established:
  - "Pattern: Versioned namespace via inline namespace v1 (ABI stability)"
  - "Pattern: Opaque handle via unique_ptr forward-declared Impl (no raw indices)"
  - "Pattern: Pimpl via .ipp inclusion at end of .hpp (header-only)"
  - "Pattern: Optional memory_resource* parameter (nullptr = default)"

requirements-completed: [FOUND-01, FOUND-02, FOUND-03, FOUND-04, FOUND-06]

# Metrics
duration: 3 min
completed: 2026-04-12
---

# Phase 1 Plan 1: Foundation and ABI Stability Summary

**C++20 header-only TDA foundation with versioned namespace, opaque handles, and std::pmr memory infrastructure**

## Performance

- **Duration:** 3 min
- **Started:** 2026-04-12T05:52:13Z
- **Completed:** 2026-04-12T05:55:26Z
- **Tasks:** 5
- **Files modified:** 7

## Accomplishments
- Core type aliases (Point3d, simplex_id_t, InputCharacteristics) in ctopo::v1 namespace
- C++20 concept definitions for FiltrationConcept, HomologyEngineConcept, DispatchPolicyConcept
- Opaque handle wrappers (filtration_handle, diagram_handle) using Pimpl pattern
- std::pmr memory infrastructure with synchronized_pool_resource and monotonic_buffer_resource support
- Master include header ctopo.hpp aggregating all public headers

## Task Commits

1. **Task 1: types.hpp** - `b43e084` (feat)
2. **Task 2: concepts.hpp** - `f92e894` (feat)
3. **Task 3: handles.hpp + handles.ipp** - `21b1c17` (feat)
4. **Task 4: memory.hpp** - `cbd36b2` (feat)
5. **Task 5: detail/pimpl.hpp + ctopo.hpp** - `bc1e169` (feat)
6. **Fix: ctopo.hpp #endif removal** - `5999a6a` (fix)

## Files Created
- `include/ctopo/types.hpp` - Core type aliases, versioned namespace declaration
- `include/ctopo/concepts.hpp` - FiltrationConcept, HomologyEngineConcept, DispatchPolicyConcept
- `include/ctopo/handles.hpp` - filtration_handle, diagram_handle class declarations
- `include/ctopo/handles.ipp` - Pimpl implementations for handles
- `include/ctopo/memory.hpp` - default_memory_resource(), tda_memory_pool, construction_memory
- `include/ctopo/detail/pimpl.hpp` - detail::pimpl<Impl> RAII wrapper
- `include/ctopo/ctopo.hpp` - Master include aggregating all headers

## Decisions Made
- Used inline namespace v1 for transparent versioned symbol access
- Handles are copyable but have no operator== (opaque semantics)
- .ipp file included at end of .hpp for Pimpl implementation visibility
- Static local inside inline function (not header-local static) to avoid ODR violations
- #pragma once for include guards (no explicit #ifndef/#define needed)

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Removed erroneous #endif from ctopo.hpp**
- **Found during:** Task 5 (final compilation verification)
- **Issue:** ctopo.hpp had both #pragma once and explicit #endif CTEOPO_CTOPO_HPP guard, causing compilation error
- **Fix:** Removed the duplicate #endif line; #pragma once is sufficient
- **Files modified:** include/ctopo/ctopo.hpp
- **Verification:** Compilation passes with g++ -std=c++20 -fsyntax-only
- **Committed in:** 5999a6a (part of Task 5 fix commit)

---

**Total deviations:** 1 auto-fixed (blocking)
**Impact on plan:** Fix necessary for compilation. No scope change.

## Issues Encountered
None other than the #endif duplicate which was auto-fixed.

## Next Phase Readiness
- Foundation headers compile successfully with C++20 compiler
- All requirement IDs (FOUND-01, FOUND-02, FOUND-03, FOUND-04, FOUND-06) satisfied
- Ready for Phase 2 (Core Algorithm) which will implement FiltrationConcept and HomologyEngineConcept
- CMake INTERFACE library configuration deferred to plan 01-02

---
*Phase: 01-foundation-and-abi-stability*
*Completed: 2026-04-12*
