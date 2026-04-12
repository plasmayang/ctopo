#pragma once
/**
 * ctopo — Opaque handle wrappers for TDA objects
 * Part of ctopo::v1 public API
 * Pimpl pattern: implementation in handles.ipp
 */

#include <memory>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
#include <utility>

#include "ctopo/storage/persistence_diagram.hpp"

namespace ctopo::v1 {

    // Forward-declared implementation types (opaque, no raw indices)
    struct filtration_handle_impl;
    struct diagram_handle_impl;

    // filtration_handle — copyable, opaque wrapper around unique_ptr<Impl>
    // Per D-02: handles are copyable but not comparable (opaque semantics)
    class filtration_handle {
    public:
        // D-04: optional memory_resource parameter
        explicit filtration_handle(std::pmr::memory_resource* mr = nullptr);
        filtration_handle(const filtration_handle&);
        filtration_handle& operator=(const filtration_handle&);
        ~filtration_handle();

        // Query interface per FiltrationConcept
        std::size_t get_simplex_count() const;
        double get_filtration_value(std::size_t simplex) const;

        // Internal access — not exposed in public API beyond this
        filtration_handle_impl& impl() const;

    private:
        std::unique_ptr<filtration_handle_impl> pImpl_;
    };

    // diagram_handle — same pattern as filtration_handle
    class diagram_handle {
    public:
        explicit diagram_handle(std::pmr::memory_resource* mr = nullptr);
        diagram_handle(const diagram_handle&);
        diagram_handle& operator=(const diagram_handle&);
        ~diagram_handle();

        // Query interface per HomologyEngineConcept
        std::vector<std::pair<double, double>> get_persistence_pairs() const;

        // get_by_dimension — pairs of a specific homology dimension
        std::span<const PersistenceDiagram::Entry> get_by_dimension(uint8_t dim) const;

        // Internal access
        diagram_handle_impl& impl() const;

    private:
        std::unique_ptr<diagram_handle_impl> pImpl_;
    };

} // namespace ctopo::v1

#include "ctopo/handles.ipp"
