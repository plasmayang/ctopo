#pragma once
/**
 * ctopo — Core type aliases and versioned namespace
 * Part of ctopo::v1 public API
 */

#include <cstddef>
#include <compare>

namespace ctopo {
    inline namespace v1 {

        // All public API symbols here
        namespace detail {
            // Internal symbols here
        }

        // Point type — minimal geometric primitive (used by FiltrationConcept)
        struct Point3d {
            double x, y, z;
            auto operator<=>(const Point3d&) const = default;
        };

        // Simplex identifier — opaque handle value type (internal use only)
        using simplex_id_t = std::size_t;

        // InputCharacteristics — passed to DispatchPolicyConcept::select_engine
        struct InputCharacteristics {
            std::size_t point_count;
            int effective_dim;
            bool exact_required;
            double threshold;
        };

    } // inline namespace v1
} // namespace ctopo
