// lower_star.ipp — Pimpl implementation (included at end of lower_star.hpp)
// This file is NOT a standalone header — included at end of .hpp

namespace ctopo::v1 {

    // LowerStarImpl — Pimpl storage for LowerStar
    struct LowerStarImpl {
        // Owns the simplicial complex (SimplexTree)
        std::unique_ptr<SimplexTree<double>> tree_;

        // Input point cloud — stored for reference
        std::vector<Point3d> points_;

        // Vertex scalar field values
        std::vector<double> vertex_values_;

        // Triangle connectivity (empty = complete graph)
        std::vector<std::array<simplex_id_t, 3>> triangles_;

        explicit LowerStarImpl(std::pmr::memory_resource* mr)
            : tree_(std::make_unique<SimplexTree<double>>(mr))
        {}
    };

    // lower_star_filtration — compute filtration value for a simplex
    // Returns max of vertex values (lower envelope per D-12)
    inline double lower_star_filtration(const std::vector<double>& vertex_values,
                                         std::span<const simplex_id_t> vertices) {
        double max_val = 0.0;
        bool first = true;
        for (simplex_id_t v : vertices) {
            double val = vertex_values[v];
            if (first || val > max_val) {
                max_val = val;
                first = false;
            }
        }
        return max_val;
    }

    // LowerStar public API implementation

    template<typename T>
    LowerStar<T>::LowerStar(std::pmr::memory_resource* mr)
        : pImpl_(std::make_unique<LowerStarImpl>(mr))
    {}

    template<typename T>
    void LowerStar<T>::set_mesh(const std::vector<std::array<simplex_id_t, 3>>& triangles) {
        pImpl_->triangles_ = triangles;
    }

    template<typename T>
    filtration_handle LowerStar<T>::compute_filtration(const std::vector<Point3d>& points,
                                                        const std::vector<double>& vertex_values) {
        // Per T-02-04: validate vertex_values.size() == points.size()
        if (vertex_values.size() != points.size()) {
            throw std::invalid_argument(
                "LowerStar: vertex_values.size() must equal points.size()");
        }

        pImpl_->points_ = points;
        pImpl_->vertex_values_ = vertex_values;

        // Reset tree with monotonic_buffer_resource for construction-phase
        // Per D-21: use monotonic_buffer_resource for construction
        std::pmr::monotonic_buffer_resource monotonic_pool;
        pImpl_->tree_ = std::make_unique<SimplexTree<double>>(&monotonic_pool);

        // Step 1: Add all vertices with their respective vertex_values as filt_value
        for (std::size_t i = 0; i < points.size(); ++i) {
            pImpl_->tree_->add_vertex(points[i], vertex_values[i]);
        }

        // Step 2: Add edges and faces based on connectivity
        if (pImpl_->triangles_.empty()) {
            // Complete graph — add edges for all pairs with filt=max(v0_val, v1_val)
            std::size_t n = points.size();
            for (std::size_t i = 0; i < n; ++i) {
                for (std::size_t j = i + 1; j < n; ++j) {
                    double filt_val = std::max(vertex_values[i], vertex_values[j]);
                    pImpl_->tree_->add_edge(i, j, filt_val);
                }
            }
        } else {
            // Mesh connectivity — only add edges that appear in triangles
            for (const auto& tri : pImpl_->triangles_) {
                simplex_id_t v0 = tri[0];
                simplex_id_t v1 = tri[1];
                simplex_id_t v2 = tri[2];

                // Add edges with max-vertex filtration
                double e01 = std::max(vertex_values[v0], vertex_values[v1]);
                double e12 = std::max(vertex_values[v1], vertex_values[v2]);
                double e20 = std::max(vertex_values[v2], vertex_values[v0]);

                simplex_id_t e0_id = pImpl_->tree_->add_edge(v0, v1, e01);
                simplex_id_t e1_id = pImpl_->tree_->add_edge(v1, v2, e12);
                simplex_id_t e2_id = pImpl_->tree_->add_edge(v2, v0, e20);

                // Add face (2-simplex) with max of 3 vertex values
                double face_filt = std::max({vertex_values[v0], vertex_values[v1], vertex_values[v2]});
                pImpl_->tree_->add_face(e0_id, e1_id, e2_id, face_filt);
            }
        }

        // Step 3: Wrap tree in filtration_handle and return
        // The handle holds a non-owning pointer to the tree for query operations
        filtration_handle handle(default_memory_resource());
        handle.impl().set_tree(pImpl_->tree_.get());
        return handle;
    }

    template<typename T>
    std::size_t LowerStar<T>::get_simplex_count() const {
        return pImpl_->tree_->get_simplex_count();
    }

    template<typename T>
    double LowerStar<T>::get_filtration_value(std::size_t simplex) const {
        return pImpl_->tree_->get_filtration_value(simplex);
    }

} // namespace ctopo::v1