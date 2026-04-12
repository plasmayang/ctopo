#pragma once
/**
 * ctopo — LowerStar filtration for CAD mesh data
 * Part of ctopo::v1 public API
 * Per D-11: Lower-star filtration for CAD mesh data (geometrically meaningful)
 * Per D-12: Lower-star extends vertex scalar field via lower envelope (max)
 */

#include <memory>
#include <vector>
#include <array>
#include <span>

#include "ctopo/types.hpp"
#include "ctopo/concepts.hpp"
#include "ctopo/memory.hpp"
#include "ctopo/storage/simplex_tree.hpp"
#include "ctopo/handles.hpp"

namespace ctopo::v1 {

    // Forward-declared implementation type (Pimpl)
    struct LowerStarImpl;

    // LowerStar — lower-star filtration for CAD mesh data
    // Extends vertex scalar field to simplices via lower envelope (max of vertex values)
    // Per D-11: geometrically meaningful for CAD mesh analysis
    // Per CORE-02: produces valid filtration_handle with geometrically meaningful
    // max-vertex extension for CAD mesh data (NOT FiltrationConcept compliant due to
    // compute_filtration signature requiring vertex_values parameter)
    template<typename T = double>
    class LowerStar {
    public:
        // T = float or double for internal computations
        // mr = optional memory resource for SimplexTree construction
        explicit LowerStar(std::pmr::memory_resource* mr = nullptr);

        // compute_filtration — build lower-star filtration from mesh
        // points: mesh vertex positions
        // vertex_values: scalar field on vertices (e.g., distance to surface, curvature)
        // For each edge (vi,vj): filt_value = max(vertex_values[vi], vertex_values[vj])
        // For each face (vi,vj,vk): filt_value = max of 3 vertex values
        // Throws std::invalid_argument if vertex_values.size() != points.size()
        filtration_handle compute_filtration(const std::vector<Point3d>& points,
                                            const std::vector<double>& vertex_values);

        // set_mesh — optional triangle connectivity specification
        // If not called, assumes complete graph (cloud data)
        // triangles: list of triangles, each triangle is array of 3 vertex indices
        void set_mesh(const std::vector<std::array<simplex_id_t, 3>>& triangles);

        // Query interface (forwarded to handle)
        std::size_t get_simplex_count() const;
        double get_filtration_value(std::size_t simplex) const;

    private:
        std::unique_ptr<LowerStarImpl> pImpl_;
    };

    // NOTE: LowerStar does NOT satisfy FiltrationConcept as currently defined.
    // FiltrationConcept.compute_filtration(points) takes ONE argument, but LowerStar's
    // compute_filtration requires TWO arguments: (points, vertex_values) because
    // CAD mesh scalar field data is essential input, not optional.
    //
    // However, CORE-02 IS satisfied: LowerStar produces a VALID filtration_handle
    // with correct max-vertex extension (face enters at max of its vertex values).
    // The query interface (get_simplex_count, get_filtration_value) matches
    // FiltrationConcept, but the construction API is fundamentally different.
    //
    // If strict FiltrationConcept compliance is required for LowerStar, the concept
    // would need redesign to support optional additional parameters (vertex_values).
    // For now, LowerStar is a separate concept ("MeshFiltration" or similar) that
    // happens to produce the same handle type.

} // namespace ctopo::v1

#include "ctopo/filtration/lower_star.ipp"