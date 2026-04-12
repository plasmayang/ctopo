// handles.ipp — Pimpl implementation (included at end of handles.hpp)
// This file is NOT a standalone header — included at end of .hpp
namespace ctopo::v1 {

    // filtration_handle_impl — forward declared, minimal stub for foundation phase
    struct filtration_handle_impl {
        std::size_t simplex_count_ = 0;
    };

    // diagram_handle_impl — forward declared, minimal stub
    struct diagram_handle_impl {
        std::vector<std::pair<double, double>> pairs_;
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

    std::size_t filtration_handle::get_simplex_count() const { return pImpl_->simplex_count_; }
    double filtration_handle::get_filtration_value(std::size_t) const { return 0.0; }
    filtration_handle_impl& filtration_handle::impl() const { return *pImpl_; }

    // diagram_handle implementation
    diagram_handle::diagram_handle(std::pmr::memory_resource*)
        : pImpl_(std::make_unique<diagram_handle_impl>()) {}
    diagram_handle::diagram_handle(const diagram_handle& other)
        : pImpl_(std::make_unique<diagram_handle_impl>(*other.pImpl_)) {}
    diagram_handle& diagram_handle::operator=(const diagram_handle& other) {
        pImpl_ = std::make_unique<diagram_handle_impl>(*other.pImpl_);
        return *this;
    }
    diagram_handle::~diagram_handle() = default;

    std::vector<std::pair<double, double>> diagram_handle::get_persistence_pairs() const {
        return pImpl_->pairs_;
    }
    diagram_handle_impl& diagram_handle::impl() const { return *pImpl_; }

} // namespace ctopo::v1
