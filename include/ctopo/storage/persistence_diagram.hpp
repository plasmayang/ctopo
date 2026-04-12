#pragma once
/**
 * ctopo — PersistenceDiagram: persistent homology output format
 * Part of ctopo::v1 public API
 * Per D-20: PersistenceDiagram output: birth-death pairs + dimension metadata
 */

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <utility>
#include <vector>

#include "ctopo/types.hpp"
#include "ctopo/memory.hpp"

namespace ctopo::v1 {

    // Forward-declared implementation type (Pimpl)
    struct PersistenceDiagramImpl;

    // PersistenceDiagram — output format for persistent homology computation
    // Stores birth-death pairs with dimension metadata per D-20
    class PersistenceDiagram {
    public:
        // Entry — a single persistence pair
        struct Entry {
            double birth;     // birth filtration value
            double death;     // death filtration value (infinity for essential pairs)
            uint8_t dimension; // homology dimension (0 = connected components, 1 = loops, etc.)
        };

        // mr = optional memory resource for allocations
        explicit PersistenceDiagram(std::pmr::memory_resource* mr = nullptr);

        // Copy constructor (deep copy of impl)
        PersistenceDiagram(const PersistenceDiagram& other);

        // Copy assignment (deep copy of impl)
        PersistenceDiagram& operator=(const PersistenceDiagram& other);

        // add_pair — add a persistence pair with dimension
        void add_pair(double birth, double death, uint8_t dimension);

        // get_pairs — all persistence pairs
        std::span<const Entry> get_pairs() const;

        // get_by_dimension — pairs of a specific homology dimension
        std::span<const Entry> get_by_dimension(uint8_t dim) const;

        // size — total number of persistence pairs
        std::size_t size() const;

        // total_persistence — sum of (death - birth) for all finite pairs
        double total_persistence() const;

        // get_persistence_pairs — compatibility shim for HomologyEngineConcept
        // Returns pairs in format {(birth, death)} ignoring dimension
        std::vector<std::pair<double, double>> get_persistence_pairs() const;

    private:
        std::unique_ptr<PersistenceDiagramImpl> pImpl_;
    };

} // namespace ctopo::v1

#include "ctopo/storage/persistence_diagram.ipp"
