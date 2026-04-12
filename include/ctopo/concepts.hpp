#pragma once
/**
 * ctopo — C++20 concept definitions for TDA abstractions
 * Part of ctopo::v1 public API
 */

#include <concepts>
#include <ranges>
#include <vector>
#include "ctopo/types.hpp"

namespace ctopo::v1 {

    // Forward-declared handle types (opaque, incomplete at this point)
    struct filtration_handle;
    struct diagram_handle;

    // FiltrationConcept (D-07)
    // Requires: compute_filtration(points) -> filtration_handle,
    //           get_simplex_count(), get_filtration_value(simplex_id)
    template<typename T>
    concept FiltrationConcept = requires(T t, const std::vector<Point3d>& points) {
        { t.compute_filtration(points) } -> std::same_as<filtration_handle>;
        { t.get_simplex_count() } -> std::same_as<std::size_t>;
        { t.get_filtration_value(std::size_t{}) } -> std::same_as<double>;
    };

    // HomologyEngineConcept (D-08)
    // Requires: compute_homology(filtration) -> diagram_handle,
    //           get_persistence_pairs()
    template<typename T>
    concept HomologyEngineConcept = requires(T t, const filtration_handle& filt) {
        { t.compute_homology(filt) } -> std::same_as<diagram_handle>;
        { t.get_persistence_pairs() } -> std::same_as<std::vector<std::pair<double, double>>>;
    };

    // DispatchPolicyConcept (D-09)
    // Requires: select_engine(input_characteristics) -> engine_type,
    //           get_engine_name()
    template<typename T>
    concept DispatchPolicyConcept = requires(T t, InputCharacteristics chars) {
        { t.select_engine(chars) };
        { t.get_engine_name() } -> std::same_as<const char*>;
    };

} // namespace ctopo::v1
