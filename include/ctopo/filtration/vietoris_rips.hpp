#pragma once
/**
 * ctopo — VietorisRips filtration for point cloud data
 * Part of ctopo::v1 public API
 * Per D-10: VietorisRips as primary filtration (distance-based, point cloud)
 * Per D-23: Use squared distance (no sqrt) to avoid precision drift
 */

#include <memory>
#include <vector>
#include <limits>

#include "ctopo/types.hpp"
#include "ctopo/concepts.hpp"
#include "ctopo/memory.hpp"
#include "ctopo/storage/simplex_tree.hpp"
#include "ctopo/handles.hpp"

namespace ctopo::v1 {

    // Forward-declared implementation type (Pimpl)
    struct VietorisRipsImpl;

    // VietorisRips — distance-based filtration for point cloud data
    // Computes Rips complex (up to 1D: vertices + edges) with squared edge distances
    // Per D-10: VR filtration = squared Euclidean distance
    // Per CORE-01: implements FiltrationConcept
    template<typename T = double>
    class VietorisRips {
    public:
        // T = float or double for internal computations
        // mr = optional memory resource for SimplexTree construction
        explicit VietorisRips(std::pmr::memory_resource* mr = nullptr);

        // compute_filtration — build full Rips complex from point cloud
        // For each edge (vi, vj), filtration = squared_euclidean_distance(pi, pj)
        // Does NOT add 2-simplices in this phase (CORE-01: VR for point cloud focuses on 0D/1D)
        // Vertices enter at t=0.0
        filtration_handle compute_filtration(const std::vector<Point3d>& points);

        // set_max_distance — optional threshold filter
        // Only edges with squared_distance <= threshold^2 are added
        void set_max_distance(double threshold);

        // Query interface (forwarded to handle)
        std::size_t get_simplex_count() const;
        double get_filtration_value(std::size_t simplex) const;

    private:
        std::unique_ptr<VietorisRipsImpl> pImpl_;
    };

    // FiltrationConcept check (compile-time)
    static_assert(FiltrationConcept<VietorisRips<double>>);

} // namespace ctopo::v1

#include "ctopo/filtration/vietoris_rips.ipp"