// handles.ipp — Pimpl implementation (included at end of handles.hpp)
// This file is NOT a standalone header — included at end of .hpp

// Forward declare SimplexTree to avoid circular dependency
// (simplex_tree.hpp includes handles.hpp, so we can't include it here)
namespace ctopo::v1 {
    template<typename T> class SimplexTree;
}

namespace ctopo::v1 {

    // filtration_handle_impl — holds non-owning pointer to SimplexTree for queries
    // The SimplexTree is owned by the filtration algorithm (e.g., VietorisRipsImpl)
    // Per D-12/D-13: stores filtration values alongside simplex data
    struct filtration_handle_impl {
        // Non-owning pointer to the SimplexTree that holds the filtration
        // Set by filtration algorithm when compute_filtration() is called
        SimplexTree<double>* tree_ = nullptr;

        std::size_t simplex_count() const {
            return tree_ ? tree_->get_simplex_count() : 0;
        }
        double get_filtration_value(std::size_t idx) const {
            return tree_ ? tree_->get_filtration_value(idx) : 0.0;
        }
        void set_tree(SimplexTree<double>* t) { tree_ = t; }
    };

    // diagram_handle_impl — wraps PersistenceDiagram to preserve dimension metadata
    struct diagram_handle_impl {
        PersistenceDiagram diagram_;

        explicit diagram_handle_impl(std::pmr::memory_resource* mr = nullptr)
            : diagram_(mr ? mr : default_memory_resource()) {}

        diagram_handle_impl(const diagram_handle_impl& other)
            : diagram_(other.diagram_) {}
    };

    // filtration_handle implementation
    filtration_handle::filtration_handle(std::pmr::memory_resource*)
        : pImpl_(std::make_unique<filtration_handle_impl>()) {}
    filtration_handle::filtration_handle(const filtration_handle& other)
        : pImpl_(std::make_unique<filtration_handle_impl>(*other.pImpl_)) {}
    filtration_handle& filtration_handle::operator=(const filtration_handle& other) {
        pImpl_ = std::make_unique<filtration_handle_impl>(*other.pImpl_);
        return *this;
    }
    filtration_handle::~filtration_handle() = default;

    std::size_t filtration_handle::get_simplex_count() const { return pImpl_->simplex_count(); }
    double filtration_handle::get_filtration_value(std::size_t idx) const { return pImpl_->get_filtration_value(idx); }
    filtration_handle_impl& filtration_handle::impl() const { return *pImpl_; }

    // diagram_handle implementation
    diagram_handle::diagram_handle(std::pmr::memory_resource* mr)
        : pImpl_(std::make_unique<diagram_handle_impl>(mr)) {}
    diagram_handle::diagram_handle(const diagram_handle& other)
        : pImpl_(std::make_unique<diagram_handle_impl>(*other.pImpl_)) {}
    diagram_handle& diagram_handle::operator=(const diagram_handle& other) {
        pImpl_ = std::make_unique<diagram_handle_impl>(*other.pImpl_);
        return *this;
    }
    diagram_handle::~diagram_handle() = default;

    std::vector<std::pair<double, double>> diagram_handle::get_persistence_pairs() const {
        return pImpl_->diagram_.get_persistence_pairs();
    }
    diagram_handle_impl& diagram_handle::impl() const { return *pImpl_; }

    std::span<const PersistenceDiagram::Entry> diagram_handle::get_by_dimension(uint8_t dim) const {
        return pImpl_->diagram_.get_by_dimension(dim);
    }

} // namespace ctopo::v1
