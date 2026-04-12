#pragma once
/**
 * ctopo — BoundaryMatrix: CSR-sparse boundary representation
 * Part of ctopo::v1 public API
 * Per D-15/D-16/D-17: CSR-style sparse storage, clearing optimization, O(n) not O(n^2)
 */

#include <cstddef>
#include <span>
#include <utility>
#include <vector>
#include <memory>

#include "ctopo/types.hpp"
#include "ctopo/memory.hpp"

namespace ctopo::v1 {

    // Forward-declared implementation type (Pimpl)
    template<typename T>
    struct BoundaryMatrixImpl;

    // Forward-declared SimplexTree (non-owning)
    template<typename T>
    class SimplexTree;

    // BoundaryMatrix — CSR-sparse boundary matrix for persistent homology
    // Columns are sorted by filtration value (ascending), each column stores (row, value) pairs.
    // Per D-15: CSR-style sparse storage
    // Per D-16: clearing optimization (zapping) for 0D/1D efficiency
    // Per D-17: must avoid O(n^2) dense explosion
    template<typename T = double>
    class BoundaryMatrix {
    public:
        // Construct from an existing SimplexTree (non-owning pointer)
        // mr = optional memory resource; nullptr uses default_memory_resource()
        explicit BoundaryMatrix(SimplexTree<T>* tree, std::pmr::memory_resource* mr = nullptr);
        ~BoundaryMatrix();
        BoundaryMatrix(const BoundaryMatrix&);
        BoundaryMatrix& operator=(const BoundaryMatrix&);
        BoundaryMatrix(BoundaryMatrix&&) noexcept;
        BoundaryMatrix& operator=(BoundaryMatrix&&) noexcept;

        // Add a column (boundary entries for a simplex)
        // col_idx: column index (simplex id)
        // entries: span of (row, value) pairs — value is +1 or -1, over F2 = 1 so presence matters
        // Entries are sorted by row ascending after insertion
        void add_column(simplex_id_t col_idx, std::span<const std::pair<simplex_id_t, double>> entries);

        // Number of columns in the matrix
        std::size_t num_columns() const;

        // Number of rows in the matrix (max row index + 1)
        std::size_t num_rows() const;

        // Get a column's entries (sorted by row ascending)
        std::vector<std::pair<simplex_id_t, double>> get_column(simplex_id_t col) const;

        // Get the filtration value of a column
        double get_filtration_value(simplex_id_t col) const;

        // zap_row — clearing optimization per D-16
        // Remove all entries with the given row index from all prior columns.
        // This is the key optimization that makes 0D/1D reduction fast.
        void zap_row(simplex_id_t row);

        // Pair — a persistent homology birth-death pair
        struct Pair {
            simplex_id_t birth;      // birth simplex id
            simplex_id_t death;      // death simplex id
            double birth_value;      // birth filtration value
            double death_value;      // death filtration value
        };

        // reduce — standard sparse reduction (Ripser-style pairwise reduction)
        // Takes output span for pairs; clears as it reduces (D-16 clearing optimization)
        // For each column in order, uses previous columns to reduce, stores Pair when pivot found.
        void reduce(std::span<Pair> pairs);

        // Simplex id to column index mapping
        simplex_id_t simplex_id_to_col(simplex_id_t id) const;

    private:
        std::unique_ptr<BoundaryMatrixImpl<T>> pImpl_;
    };

} // namespace ctopo::v1

#include "ctopo/storage/boundary_matrix.ipp"
