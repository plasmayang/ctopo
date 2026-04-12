# Feature Research

**Domain:** TDA (Topology Data Analysis) libraries for CAx kernel integration
**Researched:** 2026-04-12
**Confidence:** MEDIUM (Web search unavailable; findings based on training data, may be 6-18 months stale)

## Feature Landscape

### Table Stakes (Users Expect These)

Features users assume exist. Missing these = product feels incomplete.

| Feature | Why Expected | Complexity | Notes |
|---------|--------------|------------|-------|
| **0D Persistent Homology** | Core TDA primitive; connected components, cluster analysis | LOW | Efficient algorithms exist (Union-Find). Ripser excels here. |
| **1D Persistent Homology** | Loop/cycle detection; essential for shape boundaries | LOW | Vietoris-Rips 1D is fast. Table stakes for any TDA lib. |
| **High-Dimensional PH (2D+)** | Voids, cavities, higher-dimensional topology | MEDIUM | GUDHI handles well. More computationally intensive. |
| **Persistence Diagram Output** | Standard TDA output format; required for downstream analysis | LOW | Birth-death pairs as (dimension, birth, death) tuples. |
| **Simplicial Complex Support** | Natural representation for meshes (vertices, edges, triangles, tetrahedra) | MEDIUM | Must handle arbitrary-dimension simplices efficiently. |
| **Filtration Computation** | Weight/priority assignment for simplices | LOW | Typically geometric (distance-based) for Euclidean data. |
| **Betti Numbers** | Topological invariants per dimension | LOW | Direct output from PH computation. |

### Differentiators (Competitive Advantage)

Features that set the product apart. Not required, but valuable.

| Feature | Value Proposition | Complexity | Notes |
|---------|-------------------|------------|-------|
| **Runtime Algorithm Selection** | Project's core differentiator; select best algorithm per data/phase | HIGH | Decision framework for Ripser vs GUDHI vs Hera based on data characteristics. Requires profiling infrastructure. |
| **Alpha Complex Support** | Better for point cloud geometry than Vietoris-Rips; preserves geometry | MEDIUM | GUDHI has strong alpha complex. Useful for mesh-centric CAx integration. |
| **Cubical Complex Support** | Grid/voxel data native; common in 3D imaging | MEDIUM | GUDHI supports. Important if CAx kernels work with voxel representations. |
| **Wasserstein/Bottleneck Distance** | Persistence diagram comparison; essential for shape matching | MEDIUM | Hera optimized for this. Required for ML feature pipelines. |
| **Mesh-Aware Interfaces** | Direct CAx kernel integration (OCCT primary target) | HIGH | Need to translate mesh geometry to simplicial complexes efficiently. |
| **Zero-Copy Data Bridges** | Avoid copying mesh data from CAx kernel memory | MEDIUM | Critical for performance in production CAx integration. |
| **Header-Only with ABI Stability** | Project constraint; plugin distribution for CAx vendors | MEDIUM | Must not expose STL types in public API; Pimpl pattern likely needed. |

### Anti-Features (Commonly Requested, Often Problematic)

Features that seem good but create problems.

| Feature | Why Requested | Why Problematic | Alternative |
|---------|---------------|-----------------|-------------|
| **Distributed/Parallel Computing** | "Scale to huge datasets" appeal | Complexity explosion; network serialization, fault tolerance | Single-machine optimization first; thread-parallel within nodes only. |
| **Visualization/UI** | "Make it tangible" request | Rendering is a separate concern; not header-only compatible | Caller owns visualization; provide clean data structures they can render. |
| **General Non-Euclidean Metrics** | "Support any space" ambition | Implementation explodes; validation difficult | Restrict to Euclidean (L2) initially; document metric extensibility point. |
| **Full Complex Persistence** | "Get all dimensions" request | Memory/execution time blows up for high-dim complexes | Provide dim-specific computation; let caller specify max relevant dimension. |
| **GUI-based Configuration** | "Make it easy" request | Breaks header-only; adds platform dependencies | Runtime parameter structs; caller configures programmatically. |

## Feature Dependencies

```
[Runtime Algorithm Decision Framework]
    └──requires──> [Algorithm Wrappers (Ripser, GUDHI, Hera interfaces)]
                       └──requires──> [Core Persistence (0D PH, 1D PH, High-Dim PH)]

[Shape Recognition Use Case]
    └──requires──> [Persistence Diagrams]
                       └──requires──> [Distance Metrics (Wasserstein, Bottleneck)]

[Mesh Analysis Use Case]
    └──requires──> [Simplicial Complex Construction]
                       └──requires──> [Filtration Assignment]

[OCCT Integration Demo]
    └──requires──> [Mesh-Aware Interfaces]
                       └──requires──> [Simplicial Complex Construction]

[Zero-Copy Bridge]
    └──requires──> [ABI-Stable API Design]
                       └──requires──> [Pimpl/Opaque Pointer Pattern]
```

### Dependency Notes

- **Runtime Algorithm Selection requires Algorithm Wrappers:** Each underlying library (Ripser, GUDHI, Hera) has different interfaces. Abstract wrappers needed for runtime decision.
- **Shape Recognition requires Persistence Diagrams + Distance Metrics:** Downstream ML pipelines consume vectorized persistence representations.
- **Mesh Analysis requires Simplicial Complex + Filtration:** Mesh topology must be encoded as filtered complex before PH computation.
- **OCCT Demo requires Mesh-Aware Interfaces:** Must extract triangle/vertex data from OCCT TopoDS_Shape.
- **Zero-Copy Bridge requires ABI-Stable API:** STL types across plugin boundary cause ABI breakage. All public interfaces must use opaque handles.

## MVP Definition

### Launch With (v1)

Minimum viable product - what is needed to validate CAx integration concept.

- [ ] **0D PH Computation** - Validate runtime dispatch to fastest available (likely Ripser-style optimization)
- [ ] **1D PH Computation** - Loop detection; essential for shape boundary analysis
- [ ] **Simplicial Complex Construction** - From raw point/vertex data
- [ ] **Filtration Assignment** - Distance-based (Euclidean) for geometric data
- [ ] **Persistence Diagram Output** - Standard format for downstream consumption
- [ ] **OCCT Mesh Demo** - Extract triangle mesh from TopoDS_Shape, compute 0D/1D PH

### Add After Validation (v1.x)

Features to add once core is working.

- [ ] **High-Dimensional PH (2D+)** - Cavity detection; trigger when mesh complexity demands it
- [ ] **Alpha Complex Support** - Better geometry preservation; request-driven
- [ ] **Wasserstein Distance** - Shape matching pipelines; ML feature extraction demand
- [ ] **Cubical Complex Support** - If voxel use cases emerge from CAx integration

### Future Consideration (v2+)

Features to defer until product-market fit is established.

- [ ] **Multi-library Runtime Selection** - Full GUDHI/Hera integration beyond basic wrappers
- [ ] **Distributed Computing** - Only if single-machine optimization proves insufficient
- [ ] **Non-Euclidean Metrics** - Only if specific request from CAx vendor

## Feature Prioritization Matrix

| Feature | User Value | Implementation Cost | Priority |
|---------|------------|---------------------|----------|
| 0D PH | HIGH | LOW | P1 |
| 1D PH | HIGH | LOW | P1 |
| Simplicial Complex Construction | HIGH | MEDIUM | P1 |
| Filtration Assignment | HIGH | LOW | P1 |
| Persistence Diagram Output | HIGH | LOW | P1 |
| OCCT Integration Demo | HIGH | MEDIUM | P1 |
| Alpha Complex | MEDIUM | MEDIUM | P2 |
| High-Dim PH (2D+) | MEDIUM | MEDIUM | P2 |
| Wasserstein/Bottleneck Distance | MEDIUM | MEDIUM | P2 |
| Cubical Complex | MEDIUM | MEDIUM | P2 |
| Zero-Copy Bridge | MEDIUM | MEDIUM | P2 |
| Runtime Algorithm Selection | HIGH | HIGH | P2 |
| Distributed Computing | LOW | HIGH | P3 |
| Non-Euclidean Metrics | LOW | HIGH | P3 |

**Priority key:**
- P1: Must have for launch
- P2: Should have, add when possible
- P3: Nice to have, future consideration

## Competitor Feature Analysis

| Feature | GUDHI | Ripser | Hera | TTK | Our Approach |
|---------|-------|--------|------|-----|--------------|
| 0D PH | YES | YES | YES | YES | Runtime dispatch to best |
| 1D PH | YES | YES | YES | YES | Runtime dispatch to best |
| High-Dim PH | YES | LIMITED | YES | YES | Correctness-first |
| Alpha Complex | YES | NO | NO | YES | Add post-v1 |
| Cubical Complex | YES | NO | NO | YES | Add post-v1 |
| Simplicial Complex | YES | VR ONLY | YES | YES | Core to mesh use case |
| Filtrations | MULTI | VR ONLY | DISTANCE | MULTI | Euclidean + caller-defined |
| Distance Metrics | YES | NO | YES | YES | Wasserstein + Bottleneck |
| Header-Only | NO | YES | NO | NO | Key differentiator |
| ABI Stability | NO | NO | NO | NO | Plugin ecosystem requirement |
| OCCT Integration | EXTERNAL | NO | NO | VTK | First-class OCCT demo |
| Zero-Copy Bridge | NO | NO | NO | NO | CAx performance requirement |

### Competitor Summary

**GUDHI:** Most feature-complete. C++ with Python bindings. Not header-only. Good reference for algorithms but cannot reuse directly due to architecture.

**Ripser:** Fastest for Vietoris-Rips 0D/1D. Header-only C++. Limited to VR complexes. Excellent reference for optimization techniques.

**Hera:** Strong on distance computations (Wasserstein). C++ with Python bindings. Not header-only.

**TTK:** Visualization-focused. VTK integration. Good for debugging but not for computation-only use cases.

**Our Position:** Neither GUDHI, Ripser, nor Hera are header-only. None provide ABI stability guarantees. None have OCCT integration. We win on integration story (header-only + OCCT demo), not on raw algorithm implementation (we wrap, not rewrite).

## Sources

- GUDHI documentation (gudhi.inria.fr) - Training data
- Ripser (github.com/Ripser/ripser) - Training data
- Hera (github.com/henselwm/hera) - Training data
- Topology Toolkit (ttk.readthedocs.io) - Training data
- Project constraints from .planning/PROJECT.md

---

*Feature research for: TDA library for CAx kernel integration*
*Researched: 2026-04-12*
*Confidence: MEDIUM (Web search unavailable; validate with current documentation before implementation)*
