// persistence_diagram.ipp — Pimpl implementation (included at end of persistence_diagram.hpp)
// This file is NOT a standalone header — included at end of .hpp

#include <algorithm>
#include <cmath>
#include <limits>

namespace ctopo::v1 {

    // PersistenceDiagramImpl — Pimpl storage for PersistenceDiagram
    struct PersistenceDiagramImpl {
        // All persistence pairs
        std::vector<PersistenceDiagram::Entry> pairs_;

        // Index by dimension for efficient get_by_dimension queries
        // by_dimension_[dim] = indices into pairs_
        std::vector<std::vector<std::size_t>> by_dimension_;

        // Memory resource for allocations
        std::pmr::memory_resource* mr_;

        explicit PersistenceDiagramImpl(std::pmr::memory_resource* mr)
            : mr_(mr ? mr : default_memory_resource()) {
            // Pre-allocate dimension index for up to dim 10 (expand as needed)
            by_dimension_.resize(10);
        }

        PersistenceDiagramImpl(const PersistenceDiagramImpl& other)
            : pairs_(other.pairs_),
              by_dimension_(other.by_dimension_),
              mr_(other.mr_) {}
    };

    // PersistenceDiagram public API implementation

    inline PersistenceDiagram::PersistenceDiagram(std::pmr::memory_resource* mr)
        : pImpl_(std::make_unique<PersistenceDiagramImpl>(mr)) {}

    inline PersistenceDiagram::PersistenceDiagram(const PersistenceDiagram& other)
        : pImpl_(std::make_unique<PersistenceDiagramImpl>(*other.pImpl_)) {}

    inline PersistenceDiagram& PersistenceDiagram::operator=(const PersistenceDiagram& other) {
        if (this != &other) {
            pImpl_ = std::make_unique<PersistenceDiagramImpl>(*other.pImpl_);
        }
        return *this;
    }

    inline void PersistenceDiagram::add_pair(double birth, double death, uint8_t dimension) {
        auto* impl = pImpl_.get();

        // Expand dimension index if needed
        if (dimension >= impl->by_dimension_.size()) {
            impl->by_dimension_.resize(dimension + 1);
        }

        // Add entry to pairs and record its index
        std::size_t idx = impl->pairs_.size();
        impl->pairs_.push_back({birth, death, dimension});
        impl->by_dimension_[dimension].push_back(idx);
    }

    inline std::span<const PersistenceDiagram::Entry> PersistenceDiagram::get_pairs() const {
        return std::span<const Entry>(pImpl_->pairs_);
    }

    inline std::span<const PersistenceDiagram::Entry> PersistenceDiagram::get_by_dimension(uint8_t dim) const {
        auto* impl = pImpl_.get();
        if (dim >= impl->by_dimension_.size()) {
            return {};
        }

        // Build result by collecting entries at the indices for this dimension
        // For efficiency, we cache dimension-filtered results on first call
        // But for simplicity, just iterate each time (the vectors are typically small)
        static thread_local std::vector<Entry> cached_result;
        cached_result.clear();

        for (std::size_t idx : impl->by_dimension_[dim]) {
            cached_result.push_back(impl->pairs_[idx]);
        }

        return std::span<const Entry>(cached_result);
    }

    inline std::size_t PersistenceDiagram::size() const {
        return pImpl_->pairs_.size();
    }

    inline double PersistenceDiagram::total_persistence() const {
        double total = 0.0;
        for (const auto& entry : pImpl_->pairs_) {
            // Only sum finite pairs
            if (std::isfinite(entry.death)) {
                total += (entry.death - entry.birth);
            }
        }
        return total;
    }

    inline std::vector<std::pair<double, double>> PersistenceDiagram::get_persistence_pairs() const {
        std::vector<std::pair<double, double>> result;
        result.reserve(pImpl_->pairs_.size());
        for (const auto& entry : pImpl_->pairs_) {
            result.emplace_back(entry.birth, entry.death);
        }
        return result;
    }

} // namespace ctopo::v1
