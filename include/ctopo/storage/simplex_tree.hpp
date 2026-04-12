#pragma once
/**
 * ctopo — SimplexTree: indexed simplicial complex storage
 * Part of ctopo::v1 public API
 * Per D-12/D-13/D-14: vertex-edge-face indexed representation with filtration values
 */

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
#include <memory>

#include "ctopo/types.hpp"
#include "ctopo/memory.hpp"

namespace ctopo::v1 {

    // Forward-declared implementation type (Pimpl)
    struct SimplexTreeImpl;

    // SimplexTree — indexed simplicial complex storage
    // Stores vertices, edges, and faces with associated filtration values.
    // Provides dimension-based iteration and indexed access per D-12/D-13/D-14.
    template<typename T = double>
    class SimplexTree {
    public:
        // T = float or double (per D-12/D-13: vertex-edge-face indexed)
        // mr = optional memory resource; nullptr uses default_memory_resource()
        explicit SimplexTree(std::pmr::memory_resource* mr = nullptr);
        ~SimplexTree();
        SimplexTree(const SimplexTree&);
        SimplexTree& operator=(const SimplexTree&);
        SimplexTree(SimplexTree&&) noexcept;
        SimplexTree& operator=(SimplexTree&&) noexcept;

        // Add a vertex (0-simplex) — returns its id
        simplex_id_t add_vertex(Point3d p, double filt_value);

        // Add an edge (1-simplex) — returns its id
        // Throws std::invalid_argument if vertices are the same or edge already exists
        simplex_id_t add_edge(simplex_id_t v0, simplex_id_t v1, double filt_value);

        // Add a face (2-simplex) — returns its id
        // Throws std::invalid_argument if vertices are invalid
        simplex_id_t add_face(simplex_id_t e0, simplex_id_t e1, simplex_id_t e2, double filt_value);

        // Generic simplex addition — for dimensions >= 3
        // vertices: span of vertex ids forming the simplex
        // dim: dimension of the simplex (0=vertex, 1=edge, 2=face, etc.)
        // filt_value: filtration value for this simplex
        simplex_id_t add_simplex(std::span<const simplex_id_t> vertices, uint8_t dim, double filt_value);

        // Total simplex count across all dimensions
        std::size_t get_simplex_count() const;

        // Dimension of a specific simplex
        uint8_t get_simplex_dimension(simplex_id_t idx) const;

        // Vertices of a specific simplex
        std::vector<simplex_id_t> get_simplex_vertices(simplex_id_t idx) const;

        // Filtration value of a specific simplex
        double get_filtration_value(simplex_id_t idx) const;

        // All simplices of a given dimension — returns span for efficient iteration
        // dim 0 = vertices, dim 1 = edges, dim 2 = faces
        std::span<const simplex_id_t> by_dimension(uint8_t dim) const;

    private:
        std::unique_ptr<SimplexTreeImpl> pImpl_;
    };

} // namespace ctopo::v1

#include "ctopo/storage/simplex_tree.ipp"
