#pragma once
/**
 * ctopo — PHEngineRipser: Ripser-style persistent homology engine
 * Part of ctopo::v1 public API
 * Per D-18: PHEngineRipser as primary homology engine (0D/1D optimized, sparse reduction)
 * Per D-19: Validation against Ripser required before any optimization
 * Per D-23: Use squared distances throughout, epsilon comparison with tolerance 1e-6
 */

#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "ctopo/types.hpp"
#include "ctopo/concepts.hpp"
#include "ctopo/memory.hpp"
#include "ctopo/storage/simplex_tree.hpp"
#include "ctopo/handles.hpp"
#include "ctopo/storage/boundary_matrix.hpp"

namespace ctopo::v1 {

    // Forward-declared implementation type (Pimpl)
    template<typename T>
    struct PHEngineRipserImpl;

    // PHEngineRipser — Ripser-style persistent homology engine
    // Implements 0D/1D persistent homology using:
    //   - Union-Find for H0 (connected components = MST)
    //   - Sparse reduction with clearing optimization for H1
    // Per D-18: 0D/1D optimized, sparse reduction
    // Per D-19: Validation against Ripser required before any optimization
    template<typename T = double>
    class PHEngineRipser {
    public:
        // T = float or double for internal computations
        // mr = optional memory resource for allocations
        explicit PHEngineRipser(std::pmr::memory_resource* mr = nullptr);

        // compute_homology — full PH computation for 0D and 1D
        // Takes a filtration_handle (from VietorisRips or LowerStar)
        // Returns a diagram_handle containing persistence pairs
        // Per D-18: union-find for H0, sparse reduction+clearing for H1
        diagram_handle compute_homology(const filtration_handle& filt);

        // get_persistence_pairs — compatibility shim for HomologyEngineConcept
        // Returns pairs in format {(birth, death)} ignoring dimension
        std::vector<std::pair<double, double>> get_persistence_pairs() const;

    private:
        std::unique_ptr<PHEngineRipserImpl<T>> pImpl_;
    };

    // HomologyEngineConcept constraint check (compile-time)
    template<typename T>
    concept HomologyEngineConceptCheck = requires(T t, const filtration_handle& filt) {
        { t.compute_homology(filt) } -> std::same_as<diagram_handle>;
        { t.get_persistence_pairs() } -> std::same_as<std::vector<std::pair<double, double>>>;
    };

    // Static assert to verify PHEngineRipser satisfies HomologyEngineConcept
    static_assert(HomologyEngineConceptCheck<PHEngineRipser<double>>);

} // namespace ctopo::v1

#include "ctopo/homology/ph_ripser.ipp"
