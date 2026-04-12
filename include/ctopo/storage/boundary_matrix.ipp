// boundary_matrix.ipp — Pimpl implementation (included at end of boundary_matrix.hpp)
// This file is NOT a standalone header — included at end of .hpp
#include <algorithm>
#include <set>
#include <memory_resource>

namespace ctopo::v1 {

    // BoundaryMatrixImpl — Pimpl storage for BoundaryMatrix
    template<typename T>
    struct BoundaryMatrixImpl {
        // Non-owning pointer to the SimplexTree
        SimplexTree<T>* tree_;

        // Memory resource for allocations
        std::pmr::memory_resource* mr_;

        // CSR-style storage: column j = list of (row, value) pairs
        // columns_[col_idx] = vector of (row, value) for that column
        std::vector<std::vector<std::pair<simplex_id_t, double>>> columns_;

        // Filtration values for each column (column order is by simplex id)
        std::vector<double> column_filtration_values_;

        // Pivot row for each column (for clearing optimization, D-16)
        // pivot_row_[col] = the row index of the lowest non-zero entry in column col
        // Used to know which row to zap when a column is reduced to zero
        std::vector<simplex_id_t> pivot_row_;

        // Simplex count from the tree
        std::size_t simplex_count_;

        explicit BoundaryMatrixImpl(SimplexTree<T>* tree, std::pmr::memory_resource* mr)
            : tree_(tree)
            , mr_(mr ? mr : ctopo::v1::default_memory_resource())
            , simplex_count_(tree ? tree->get_simplex_count() : 0)
        {
            // Pre-size columns to match simplex count
            if (simplex_count_ > 0) {
                columns_.resize(simplex_count_);
                column_filtration_values_.resize(simplex_count_, 0.0);
                pivot_row_.resize(simplex_count_, static_cast<simplex_id_t>(-1));
            }
        }
    };

    // BoundaryMatrix public API implementation

    template<typename T>
    BoundaryMatrix<T>::BoundaryMatrix(SimplexTree<T>* tree, std::pmr::memory_resource* mr)
        : pImpl_(std::make_unique<BoundaryMatrixImpl<T>>(tree, mr)) {}

    template<typename T>
    BoundaryMatrix<T>::~BoundaryMatrix() = default;

    template<typename T>
    BoundaryMatrix<T>::BoundaryMatrix(const BoundaryMatrix& other)
        : pImpl_(std::make_unique<BoundaryMatrixImpl<T>>(*other.pImpl_)) {}

    template<typename T>
    BoundaryMatrix<T>& BoundaryMatrix<T>::operator=(const BoundaryMatrix& other) {
        pImpl_ = std::make_unique<BoundaryMatrixImpl<T>>(*other.pImpl_);
        return *this;
    }

    template<typename T>
    BoundaryMatrix<T>::BoundaryMatrix(BoundaryMatrix&&) noexcept = default;

    template<typename T>
    BoundaryMatrix<T>& BoundaryMatrix<T>::operator=(BoundaryMatrix&&) noexcept = default;

    template<typename T>
    void BoundaryMatrix<T>::add_column(simplex_id_t col_idx,
                                        std::span<const std::pair<simplex_id_t, double>> entries) {
        if (col_idx >= pImpl_->columns_.size()) {
            // Expand if needed
            pImpl_->columns_.resize(col_idx + 1);
            pImpl_->column_filtration_values_.resize(col_idx + 1, 0.0);
            pImpl_->pivot_row_.resize(col_idx + 1, static_cast<simplex_id_t>(-1));
        }

        auto& col = pImpl_->columns_[col_idx];
        col.clear();
        col.reserve(entries.size());
        for (const auto& [row, val] : entries) {
            col.emplace_back(row, val);
        }
        // Sort by row ascending (CSR requirement)
        std::sort(col.begin(), col.end(),
                  [](const auto& a, const auto& b) { return a.first < b.first; });

        // Store filtration value from tree if available
        if (pImpl_->tree_ && col_idx < pImpl_->tree_->get_simplex_count()) {
            pImpl_->column_filtration_values_[col_idx] = pImpl_->tree_->get_filtration_value(col_idx);
        }

        // Update pivot row (lowest non-zero row)
        if (!col.empty()) {
            pImpl_->pivot_row_[col_idx] = col[0].first;
        } else {
            pImpl_->pivot_row_[col_idx] = static_cast<simplex_id_t>(-1);
        }
    }

    template<typename T>
    std::size_t BoundaryMatrix<T>::num_columns() const {
        return pImpl_->columns_.size();
    }

    template<typename T>
    std::size_t BoundaryMatrix<T>::num_rows() const {
        std::size_t max_row = 0;
        for (const auto& col : pImpl_->columns_) {
            for (const auto& [row, val] : col) {
                if (row >= max_row) max_row = row + 1;
            }
        }
        return max_row;
    }

    template<typename T>
    std::vector<std::pair<simplex_id_t, double>> BoundaryMatrix<T>::get_column(simplex_id_t col) const {
        if (col >= pImpl_->columns_.size()) {
            return {};
        }
        return pImpl_->columns_[col];
    }

    template<typename T>
    double BoundaryMatrix<T>::get_filtration_value(simplex_id_t col) const {
        if (col >= pImpl_->column_filtration_values_.size()) {
            return 0.0;
        }
        return pImpl_->column_filtration_values_[col];
    }

    template<typename T>
    void BoundaryMatrix<T>::zap_row(simplex_id_t row) {
        // For each column, remove any entry with this row
        for (auto& col : pImpl_->columns_) {
            col.erase(
                std::remove_if(col.begin(), col.end(),
                               [row](const auto& entry) { return entry.first == row; }),
                col.end()
            );
        }
        // After zapping, recompute pivot rows for affected columns
        for (std::size_t c = 0; c < pImpl_->columns_.size(); ++c) {
            auto& col = pImpl_->columns_[c];
            if (!col.empty()) {
                pImpl_->pivot_row_[c] = col[0].first;
            } else {
                pImpl_->pivot_row_[c] = static_cast<simplex_id_t>(-1);
            }
        }
    }

    template<typename T>
    void BoundaryMatrix<T>::reduce(std::span<Pair> pairs) {
        std::size_t pair_idx = 0;
        std::size_t n = num_columns();

        // Ripser-style pairwise reduction
        // Process columns in order (already sorted by filtration value)
        for (simplex_id_t col = 0; col < n && pair_idx < pairs.size(); ++col) {
            auto& column = pImpl_->columns_[col];

            // Skip empty columns
            if (column.empty()) continue;

            // Get the pivot row of this column
            simplex_id_t pivot = column[0].first;

            // Reduction loop: use previous columns to reduce this one
            // Look for a column with the same pivot row
            for (simplex_id_t other = 0; other < col && pair_idx < pairs.size(); ++other) {
                const auto& other_col = pImpl_->columns_[other];

                if (other_col.empty()) continue;

                simplex_id_t other_pivot = other_col[0].first;

                // If other column has the same pivot, add it to current column (F2)
                if (other_pivot == pivot) {
                    // Add other column to current column (F2: addition = XOR)
                    // Merge other_col into column
                    for (const auto& [r, v] : other_col) {
                        // Check if row r exists in column
                        auto it = std::find_if(column.begin(), column.end(),
                                               [r](const auto& e) { return e.first == r; });
                        if (it != column.end()) {
                            // Remove the entry (cancels out in F2)
                            column.erase(it);
                        } else {
                            // Add the entry
                            column.emplace_back(r, v);
                        }
                    }

                    // Re-sort and update pivot
                    std::sort(column.begin(), column.end(),
                              [](const auto& a, const auto& b) { return a.first < b.first; });

                    if (column.empty()) {
                        pivot = static_cast<simplex_id_t>(-1);
                        break;
                    }
                    pivot = column[0].first;

                    // Zap the row of the other column (D-16 clearing optimization)
                    zap_row(other_pivot);
                }
            }

            // If column reduced to empty, this is a birth event
            // If column has a pivot, record the birth-death pair
            if (!column.empty()) {
                simplex_id_t death_simplex = col;
                simplex_id_t birth_simplex = column[0].first;

                if (birth_simplex < n && death_simplex < n) {
                    double birth_val = get_filtration_value(birth_simplex);
                    double death_val = get_filtration_value(death_simplex);

                    if (pair_idx < pairs.size()) {
                        pairs[pair_idx++] = {birth_simplex, death_simplex, birth_val, death_val};
                    }
                }

                // Zap the pivot row (D-16 clearing optimization)
                zap_row(column[0].first);
            }
        }
    }

    template<typename T>
    simplex_id_t BoundaryMatrix<T>::simplex_id_to_col(simplex_id_t id) const {
        return id;  // Direct mapping in this implementation
    }

} // namespace ctopo::v1
