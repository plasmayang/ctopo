// simplex_tree.ipp — Pimpl implementation (included at end of simplex_tree.hpp)
// This file is NOT a standalone header — included at end of .hpp
#include <algorithm>

namespace ctopo::v1 {

    // Simplex — atomic storage unit for a single simplex
    struct Simplex {
        std::vector<simplex_id_t> vertices;  // vertex ids forming this simplex
        uint8_t dimension;                    // 0=vertex, 1=edge, 2=face, etc.
        double filtration_value;             // per D-13: store alongside simplex data
    };

    // SimplexTreeImpl — Pimpl storage for SimplexTree
    struct SimplexTreeImpl {
        // Flat storage: simplices_[id] = Simplex with that id
        std::vector<Simplex> simplices_;

        // Dimension index: by_dimension_[dim] = list of simplex_ids of that dimension
        // dim 0 = vertices, dim 1 = edges, dim 2 = faces
        std::vector<std::vector<simplex_id_t>> by_dimension_;

        // Memory resource for construction-phase allocations
        // Per D-21: use monotonic_buffer_resource for construction
        std::pmr::memory_resource* mr_;

        // Track the next simplex id
        simplex_id_t next_id_ = 0;

        explicit SimplexTreeImpl(std::pmr::memory_resource* mr)
            : mr_(mr ? mr : default_memory_resource())
        {
            // Pre-allocate dimension index for up to dim 2 (expand as needed)
            by_dimension_.resize(3);
        }

        // Helper: compute max filtration value among vertices (used for edge/face filtration)
        double max_filtration_of_vertices(std::span<const simplex_id_t> verts) const {
            double max_filt = 0.0;
            bool first = true;
            for (simplex_id_t vid : verts) {
                if (first || simplices_[vid].filtration_value > max_filt) {
                    max_filt = simplices_[vid].filtration_value;
                    first = false;
                }
            }
            return max_filt;
        }

        // Ensure dimension index has capacity for dim
        void ensure_dimension(std::size_t dim) {
            if (dim >= by_dimension_.size()) {
                by_dimension_.resize(dim + 1);
            }
        }

        // Add a simplex to the tree
        simplex_id_t add_simplex_internal(std::vector<simplex_id_t> vertices, uint8_t dim, double filt_value) {
            ensure_dimension(dim);
            simplex_id_t id = next_id_++;
            simplices_.push_back(Simplex{std::move(vertices), dim, filt_value});
            by_dimension_[dim].push_back(id);
            return id;
        }
    };

    // SimplexTree public API implementation

    template<typename T>
    SimplexTree<T>::SimplexTree(std::pmr::memory_resource* mr)
        : pImpl_(std::make_unique<SimplexTreeImpl>(mr)) {}

    template<typename T>
    SimplexTree<T>::~SimplexTree() = default;

    template<typename T>
    SimplexTree<T>::SimplexTree(const SimplexTree& other)
        : pImpl_(std::make_unique<SimplexTreeImpl>(*other.pImpl_)) {}

    template<typename T>
    SimplexTree<T>& SimplexTree<T>::operator=(const SimplexTree& other) {
        pImpl_ = std::make_unique<SimplexTreeImpl>(*other.pImpl_);
        return *this;
    }

    template<typename T>
    SimplexTree<T>::SimplexTree(SimplexTree&&) noexcept = default;

    template<typename T>
    SimplexTree<T>& SimplexTree<T>::operator=(SimplexTree&&) noexcept = default;

    template<typename T>
    simplex_id_t SimplexTree<T>::add_vertex(Point3d, double filt_value) {
        return pImpl_->add_simplex_internal({}, 0, filt_value);
    }

    template<typename T>
    simplex_id_t SimplexTree<T>::add_edge(simplex_id_t v0, simplex_id_t v1, double filt_value) {
        // Validate vertex ids
        if (v0 >= pImpl_->simplices_.size() || v1 >= pImpl_->simplices_.size()) {
            throw std::out_of_range("vertex id out of range");
        }
        if (v0 == v1) {
            throw std::invalid_argument("edge cannot connect a vertex to itself");
        }

        // Check for duplicate edge (edges are unordered)
        for (simplex_id_t existing_id : pImpl_->by_dimension_[1]) {
            const auto& existing_verts = pImpl_->simplices_[existing_id].vertices;
            if ((existing_verts[0] == v0 && existing_verts[1] == v1) ||
                (existing_verts[0] == v1 && existing_verts[1] == v0)) {
                throw std::invalid_argument("edge already exists");
            }
        }

        std::vector<simplex_id_t> verts = {v0, v1};
        return pImpl_->add_simplex_internal(std::move(verts), 1, filt_value);
    }

    template<typename T>
    simplex_id_t SimplexTree<T>::add_face(simplex_id_t e0, simplex_id_t e1, simplex_id_t e2, double filt_value) {
        // Validate edge ids
        if (e0 >= pImpl_->simplices_.size() || e1 >= pImpl_->simplices_.size() || e2 >= pImpl_->simplices_.size()) {
            throw std::out_of_range("simplex id out of range");
        }
        if (pImpl_->simplices_[e0].dimension != 1 || pImpl_->simplices_[e1].dimension != 1 || pImpl_->simplices_[e2].dimension != 1) {
            throw std::invalid_argument("face requires three edges");
        }

        // Validate that edges form a valid triangle (they must share vertices)
        const auto& ev0 = pImpl_->simplices_[e0].vertices;
        const auto& ev1 = pImpl_->simplices_[e1].vertices;
        const auto& ev2 = pImpl_->simplices_[e2].vertices;

        // Collect all vertices from edges
        std::vector<simplex_id_t> face_verts;
        face_verts.insert(face_verts.end(), ev0.begin(), ev0.end());
        face_verts.insert(face_verts.end(), ev1.begin(), ev1.end());
        face_verts.insert(face_verts.end(), ev2.begin(), ev2.end());
        // face_verts now has 6 entries (2 per edge)
        // We need exactly 3 unique vertices for a valid triangle

        // Sort and find unique
        std::sort(face_verts.begin(), face_verts.end());
        face_verts.erase(std::unique(face_verts.begin(), face_verts.end()), face_verts.end());

        if (face_verts.size() != 3) {
            throw std::invalid_argument("edges do not form a valid triangle (must share vertices)");
        }

        std::vector<simplex_id_t> verts = {e0, e1, e2};
        return pImpl_->add_simplex_internal(std::move(verts), 2, filt_value);
    }

    template<typename T>
    simplex_id_t SimplexTree<T>::add_simplex(std::span<const simplex_id_t> vertices, uint8_t dim, double filt_value) {
        // Validate all vertex ids
        for (simplex_id_t vid : vertices) {
            if (vid >= pImpl_->simplices_.size()) {
                throw std::out_of_range("vertex id out of range");
            }
        }

        std::vector<simplex_id_t> verts(vertices.begin(), vertices.end());
        return pImpl_->add_simplex_internal(std::move(verts), dim, filt_value);
    }

    template<typename T>
    std::size_t SimplexTree<T>::get_simplex_count() const {
        return pImpl_->simplices_.size();
    }

    template<typename T>
    uint8_t SimplexTree<T>::get_simplex_dimension(simplex_id_t idx) const {
        if (idx >= pImpl_->simplices_.size()) {
            throw std::out_of_range("simplex id out of range");
        }
        return pImpl_->simplices_[idx].dimension;
    }

    template<typename T>
    std::vector<simplex_id_t> SimplexTree<T>::get_simplex_vertices(simplex_id_t idx) const {
        if (idx >= pImpl_->simplices_.size()) {
            throw std::out_of_range("simplex id out of range");
        }
        return pImpl_->simplices_[idx].vertices;
    }

    template<typename T>
    double SimplexTree<T>::get_filtration_value(simplex_id_t idx) const {
        if (idx >= pImpl_->simplices_.size()) {
            throw std::out_of_range("simplex id out of range");
        }
        return pImpl_->simplices_[idx].filtration_value;
    }

    template<typename T>
    std::span<const simplex_id_t> SimplexTree<T>::by_dimension(uint8_t dim) const {
        if (dim >= pImpl_->by_dimension_.size()) {
            return {};
        }
        return std::span<const simplex_id_t>(pImpl_->by_dimension_[dim]);
    }

} // namespace ctopo::v1
