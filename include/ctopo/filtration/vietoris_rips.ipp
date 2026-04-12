// vietoris_rips.ipp — Pimpl implementation (included at end of vietoris_rips.hpp)
// This file is NOT a standalone header — included at end of .hpp

namespace ctopo::v1 {

    // VietorisRipsImpl — Pimpl storage for VietorisRips
    struct VietorisRipsImpl {
        // Owns the simplicial complex (SimplexTree)
        std::unique_ptr<SimplexTree<double>> tree_;

        // Input point cloud — stored for distance computation
        std::vector<Point3d> points_;

        // Max edge distance threshold (squared comparison)
        // Default infinity means no filtering
        double max_distance_sq_ = std::numeric_limits<double>::infinity();

        explicit VietorisRipsImpl(std::pmr::memory_resource* mr)
            : tree_(std::make_unique<SimplexTree<double>>(mr))
        {}
    };

    // squared_distance — Euclidean squared distance (no sqrt per D-23)
    // Returns (p.x-q.x)^2 + (p.y-q.y)^2 + (p.z-q.z)^2
    inline double squared_distance(const Point3d& p, const Point3d& q) {
        double dx = p.x - q.x;
        double dy = p.y - q.y;
        double dz = p.z - q.z;
        return dx*dx + dy*dy + dz*dz;
    }

    // VietorisRips public API implementation

    template<typename T>
    VietorisRips<T>::VietorisRips(std::pmr::memory_resource* mr)
        : pImpl_(std::make_unique<VietorisRipsImpl>(mr))
    {}

    template<typename T>
    void VietorisRips<T>::set_max_distance(double threshold) {
        pImpl_->max_distance_sq_ = threshold * threshold;
    }

    template<typename T>
    filtration_handle VietorisRips<T>::compute_filtration(const std::vector<Point3d>& points) {
        // Store points for distance computation
        pImpl_->points_ = points;

        // Reset tree with monotonic_buffer_resource for construction-phase
        // Per D-21: use monotonic_buffer_resource for construction
        std::pmr::monotonic_buffer_resource monotonic_pool;
        pImpl_->tree_ = std::make_unique<SimplexTree<double>>(&monotonic_pool);

        // Step 1: Add all points as 0-simplices with filt_value=0.0 (vertices enter at t=0)
        for (const Point3d& p : points) {
            pImpl_->tree_->add_vertex(p, 0.0);
        }

        // Step 2: For each pair (i,j) where i<j, compute squared distance
        // If d2 <= max_distance_sq_, add as 1-simplex with filt_value=d2
        std::size_t n = points.size();
        for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t j = i + 1; j < n; ++j) {
                double d2 = squared_distance(points[i], points[j]);
                if (d2 <= pImpl_->max_distance_sq_) {
                    pImpl_->tree_->add_edge(i, j, d2);
                }
            }
        }

        // Step 3: Wrap tree in filtration_handle and return
        // The handle holds a non-owning pointer to the tree for query operations
        filtration_handle handle(default_memory_resource());
        handle.impl().set_tree(pImpl_->tree_.get());
        return handle;
    }

    template<typename T>
    std::size_t VietorisRips<T>::get_simplex_count() const {
        return pImpl_->tree_->get_simplex_count();
    }

    template<typename T>
    double VietorisRips<T>::get_filtration_value(std::size_t simplex) const {
        return pImpl_->tree_->get_filtration_value(simplex);
    }

} // namespace ctopo::v1