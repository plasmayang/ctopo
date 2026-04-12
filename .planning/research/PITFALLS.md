# Pitfalls Research

**Domain:** TDA (Topology Data Analysis) C++ Library Development
**Researched:** 2026-04-12
**Confidence:** MEDIUM

*Note: WebSearch was unavailable during research. Findings are sourced from direct documentation review of Ripser, DIPHA, GUDHI, and scikit-tda repositories. Some claims are inferred from implementation patterns and carry LOW confidence — validate with domain experts before critical decisions.*

## Critical Pitfalls

### Pitfall 1: Incorrect Persistence Pair Computation

**What goes wrong:**
The core PH algorithm returns incorrect persistence pairs (birth/death values swapped or pairs missing), producing mathematically valid-looking but semantically wrong results for shape analysis.

**Why it happens:**
Boundary matrix reduction is subtle. The standard algorithm requires careful handling of reduction rules, equivalence classes, and pair matching. Implementations often have off-by-one errors in cell indexing or incorrectly implement the "clearing" optimization. DIPHA's documentation explicitly notes that naive primal computation can be significantly slower and notes the need for boundary-to-coboundary conversion via a `dualize` utility for the dualized algorithm to work correctly.

**How to avoid:**
- Use reference implementations (Ripser, PHAT) for validation
- Implement test suite with known ground-truth filtrations (e.g., a single circle should produce one H1 persistence pair)
- Verify against established libraries on standard test cases before declaring correctness
- The clearing optimization (zapping) must be implemented carefully — clearing a column invalidates future reductions if not tracked correctly

**Warning signs:**
- Results differ from Ripser/GUDHI on identical inputs
- H0 pairs don't satisfy the expected minimum spanning tree relationship
- Birth values > death values (pairs should have birth <= death)
- Large number of "infinite" persistence pairs

**Phase to address:**
Phase 2 (Core Algorithm) — must establish correctness before any optimization

---

### Pitfall 2: Dense Matrix Explosion for Large Simplicial Complexes

**What goes wrong:**
Storing the full boundary matrix as a dense 2D array causes memory to explode. A complex with 100K simplices requires a 100K x 100K matrix — 10^10 entries, impossible in practice.

**Why it happens:**
Naive implementations don't consider that boundary matrices are sparse. Each d-simplex has only (d+1) boundaries. The DIPHA documentation explicitly mentions their use of "efficient data structure developed in the PHAT project" as a deliberate optimization, implying naive dense representations are a known failure mode.

**How to avoid:**
- Use sparse data structures from day one (std::vector of std::vector, compressed sparse row)
- Study PHAT library's data structure choices (brick, naive, heap, bitpivoting)
- For 0D/1D PH, exploit the fact that H0 is just MST and H1 pairs can be computed with union-find more efficiently
- Preallocate capacity based on expected sparsity, not dense dimensions

**Warning signs:**
- Memory usage grows as O(n^2) instead of O(n)
- Out-of-memory errors on datasets with >10K points
- Profiling shows dense matrix allocation dominates runtime

**Phase to address:**
Phase 2 (Core Algorithm) — fundamental data structure decision

---

### Pitfall 3: Suboptimal 0D/1D Algorithm Selection

**What goes wrong:**
Using the full PH pipeline for 0D and 1D homology wastes orders of magnitude of compute. Union-find algorithms are O(n alpha(n)) for H0 and can handle H1 far more efficiently than general reduction.

**Why it happens:**
0D PH is equivalent to computing connected components via MST — no matrix reduction needed. 1D PH can be solved with union-find plus cycle detection. DIPHA documentation explicitly notes that the `--dual` flag "dramatically improves running time in some cases" and that `--upper_dim D` is mandatory for distance matrices, showing that dimension restriction is an essential optimization.

**How to avoid:**
- Recognize that 0D PH = single-linkage clustering via union-find
- Implement specialized 1D algorithm using union-find with rank
- For 1D PH on point clouds, use the chordal graph / Rips graph structure
- Only invoke full matrix reduction for H2+ when actually needed
- Expose dimension restriction as a runtime option

**Warning signs:**
- 0D PH takes comparable time to 1D PH on same dataset
- Profile shows heavy matrix operations for H0
- Not using dualization when input is known to benefit

**Phase to address:**
Phase 3 (Performance) — optimization targets 0D/1D specifically

---

### Pitfall 4: Missing Filtration Semantics for CAD Geometry

**What goes wrong:**
Using wrong filtration type produces geometrically meaningless results. For CAD meshes, lower-star filtration on vertex scalar fields is the standard, but inappropriate filtrations (e.g., weight-based for point clouds) produce spurious features.

**Why it happens:**
Filtration determines the order in which simplices enter the complex. DIPHA notes that for image data, "using anything other than the lower-star filtration on a cubical complex can be suboptimal." CAD geometry often has specific semantic meanings attached to distance from features, thickness, curvature — wrong filtration ignores this.

**How to avoid:**
- Lower-star filtration: for each vertex, use its scalar value as filtration time; each simplex enters when its highest-vertex value is reached
- Understand the difference between Rips (metric) and Vietoris-Rips filtrations
- For signed distance fields from CAD, ensure proper handling of positive/negative distances
- Provide explicit filtration choice in API, don't assume

**Warning signs:**
- H0 components don't correspond to geometrically connected parts
- Results sensitive to noise rather than geometric features
- Persistence diagrams differ significantly from established CAD analysis tools

**Phase to address:**
Phase 2 (Core Algorithm) — filtration choice is fundamental

---

### Pitfall 5: ABI Violation via Template Instantiation

**What goes wrong:**
Header-only library with templates causes ODR violations across translation units, duplicate symbols, or ABI incompatibilities when integrated into host plugins compiled with different compilers/flags.

**Why it happens:**
Templates instantiate at each use site. If the host kernel (OCCT) and plugin are compiled with different compiler versions or flags, template instantiations may not match. Inline functions with static locals violate the One Definition Rule across DSO boundaries. Explicit template instantiation (avoiding header instantiation) breaks header-only promise.

**How to avoid:**
- Use `inline` explicitly on all template functions defined in headers
- Avoid static local variables in inline functions across DSO boundaries
- Prefer concrete types over concepts in instantiations visible across ABI boundaries
- Consider `extern template` declarations for expensive instantiations
- Use versioned namespaces to prevent symbol collisions
- Test ABI stability by compiling the same header with different compiler flags

**Warning signs:**
- Plugin loads but crashes with subtle numerical errors
- Different results across optimization levels (-O0 vs -O3)
- ODR violations detected by linker
- Template-heavy code fails when integrated into OCCT

**Phase to address:**
Phase 1 (Foundation) — architecture decision with long-term consequences

---

### Pitfall 6: Unstable API from Missing Type Erasure Strategy

**What goes wrong:**
API exposes internal types (simplex handles, filtration values) directly, creating brittle integration. Changing internal representation breaks all callers.

**Why it happens:**
Early implementations expose std::vector indices or raw pointers as simplex handles. Once users depend on these, refactoring internal representation is impossible without breaking ABI.

**How to avoid:**
- Use opaque handles (type-erased or RAII-wrapped) for all externally visible entities
- Follow the Rule of Zero: don't expose raw resources
- Provide value types only for immutable data (persistence pairs, diagrams)
- Version the API explicitly (v1 namespace, v2 namespace) for major changes
- GUDHI's approach of separating interface from implementation is instructive

**Warning signs:**
- Users casting raw indices to access simplex data
- Frequent API breaks in minor versions
- Cannot change internal data structure without major version bump

**Phase to address:**
Phase 1 (Foundation) — API design before implementation

---

### Pitfall 7: Endianness and Precision Issues in Data Exchange

**What goes wrong:**
Binary formats assume little-endian or specific double representation, causing silent data corruption on big-endian systems or when exchanging data with visualization tools.

**Why it happens:**
DIPHA explicitly documents that all file formats use "little-endian binary format" with specific 64-bit integer and IEEE 754 double requirements. Ignoring this causes cross-platform failures.

**How to avoid:**
- Never assume native byte order for binary data
- Use ntohl/htonl and proper double-to-bytes conversion
- For CAD integration, prefer text-based or well-documented binary formats
- Add magic numbers/version headers to detect format mismatches
- Validate on both little-endian and big-endian systems if cross-platform matters

**Warning signs:**
- Results differ between Linux (little-endian) and potential big-endian deployments
- Binary data appears valid but values are garbage
- Cross-platform users report inconsistent results

**Phase to address:**
Phase 1 (Foundation) — cross-platform requirement

---

### Pitfall 8: Ignoring Numerical Precision in Persistence Computation

**What goes wrong:**
Floating-point errors accumulate, causing incorrect persistence pairings or H0/H1 pairs to be computed incorrectly. A simplex that should die early may have an inflated death value due to accumulated error.

**Why it happens:**
Filtration values are often computed from distances, which involve square roots and floating-point arithmetic. The matrix reduction algorithm can amplify these errors, particularly when using approximate comparisons.

**How to avoid:**
- Use exact arithmetic for filtration values when possible (e.g., squared distances to avoid sqrt)
- Use epsilon comparisons with proper tolerance propagation
- Consider using integer arithmetic for grid-based CAD data where coordinates are exact
- Ripser uses "compressed distance matrix" and explicit thresholding to avoid this issue
- DIPHA notes the need for "careful handling during file I/O to avoid precision loss"

**Warning signs:**
- Persistence values differ slightly between runs with identical input
- Very small but non-zero persistence pairs on noise-free data
- H0 pairs have birth > 0 when they should be 0

**Phase to address:**
Phase 2 (Core Algorithm) — correctness requirement

---

## Technical Debt Patterns

| Shortcut | Immediate Benefit | Long-term Cost | When Acceptable |
|----------|-------------------|----------------|-----------------|
| Using dense boundary matrix | Simpler code | OOM on realistic inputs | Never — fundamental architectural flaw |
| Skipping dualization | No preprocessing needed | 2-10x slower on many inputs | Only for H0-only computations |
| Exposing raw indices as handles | Faster access | Cannot refactor internals | Never — breaks ABI stability |
| Using double for all computations | Simpler types | Precision issues | Only if inputs are already float/double with tolerance |
| No explicit versioning | Faster initial release | Breaking changes impossible | Only for internal/prototype code |
| Single-threaded by default | Simpler debugging | Fails to utilize hardware | MVP only, must add threading before production |

---

## Integration Gotchas

| Integration | Common Mistake | Correct Approach |
|-------------|----------------|------------------|
| OCCT Geometry | Using arbitrary point coordinates without respecting OCCT's unit system | Normalize or document expected units; fail loudly on unit mismatch |
| Mesh Data | Assuming manifold meshes; CAD meshes may have non-manifold edges | Validate mesh topology before building simplicial complex |
| Distance Fields | Assuming SDF values are exact; CAD tolerance causes ~0 values | Use epsilon comparison; consider signed vs unsigned distance |
| Visualization | Outputting persistence diagrams without coordinate context | Include filtration value ranges and units in output |
| Parallel Execution | Race conditions in shared data structures during reduction | Use thread-local structures; synchronize only at reduction boundaries |

---

## Performance Traps

| Trap | Symptoms | Prevention | When It Breaks |
|------|----------|------------|----------------|
| Dense matrix allocation | Memory grows as O(n^2); OOM at 10K simplices | Sparse structures from day one | Already at moderate scale |
| No dimension restriction | Computes unnecessary H2, H3, ... | Runtime option to limit dimension | Always for 0D/1D target |
| Naive hash function | 30% slower than optimal (Ripser benchmark) | Use robin_hood hashing | At all scales |
| No filtration threshold | Processes entire complex when only features above threshold needed | Implement threshold-based early termination | Large noisy datasets |
| Full reduction for 0D | Union-find bypassable but not bypassed | Explicit 0D fast path | Every computation |
| No lazy evaluation | Computing full diagram when only top-N pairs needed | Range-based API that computes on demand | Interactive applications |

---

## "Looks Done But Isn't" Checklist

- [ ] **PH Implementation:** Often missing proper clearing optimization — verify against Ripser output
- [ ] **0D PH:** Often implemented with full matrix reduction instead of union-find — verify O(n) behavior
- [ ] **Filtration:** Often hardcoded instead of runtime-selectable — verify lower-star works on CAD meshes
- [ ] **ABI Stability:** Often has static locals in inline functions — verify no ODR violations across DSOs
- [ ] **API Handles:** Often exposes raw indices instead of opaque handles — verify internal refactoring is safe
- [ ] **Memory:** Often uses dense matrix — verify sparse structure used; test at 100K simplex scale

---

## Recovery Strategies

| Pitfall | Recovery Cost | Recovery Steps |
|---------|---------------|----------------|
| Incorrect persistence pairs | HIGH | Rewrite core algorithm; re-validate all test cases |
| Dense matrix explosion | HIGH | Complete data structure redesign; significant API impact |
| ABI violations | VERY HIGH | Break ABI versioning; may require major version bump |
| Wrong filtration semantics | MEDIUM | Add filtration parameter; may need API addition |
| Endianness issues | LOW | Add byte-order utilities; fix in I/O layer only |
| Numerical precision | MEDIUM | Add epsilon tolerance; re-tune for exact integer inputs |

---

## Pitfall-to-Phase Mapping

| Pitfall | Prevention Phase | Verification |
|---------|------------------|--------------|
| Incorrect persistence pairs | Phase 2 | Compare output against Ripser on standard test datasets |
| Dense matrix explosion | Phase 2 | Memory profiling at 100K simplex scale; no OOM |
| Suboptimal 0D/1D | Phase 3 | Benchmark vs general PH; expect 10x+ speedup |
| Wrong filtration | Phase 2 | Test on CAD mesh with known features |
| ABI violation via templates | Phase 1 | Linker test across optimization levels |
| Unstable API | Phase 1 | Internal refactoring doesn't break ABI |
| Endianness issues | Phase 1 | Test on different platforms; binary I/O validated |
| Numerical precision | Phase 2 | Deterministic results on integer-coordinate inputs |

---

## Sources

- DIPHA repository documentation (https://github.com/DIPHA/dipha) — distributed PH architecture, dualization overhead, data format concerns
- Ripser.py repository (https://github.com/scikit-tda/ripser) — robin_hood optimization, build issues, installation platform pitfalls
- scikit-tda documentation — general TDA library considerations
- GUDHI community discussions — implied common pitfalls via project design choices
- PHAT library (referenced by DIPHA) — boundary matrix data structure evolution

*LOW confidence findings marked: some conclusions inferred from implementation patterns rather than explicit documentation. Validate with TDA library maintainers.*
