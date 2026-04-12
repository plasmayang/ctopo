#pragma once
/**
 * ctopo — std::pmr memory infrastructure
 * Part of ctopo::v1 public API
 * Per D-04: synchronized_pool_resource with new_delete_resource fallback
 */

#include <memory_resource>
#include <array>

namespace ctopo::v1 {

    // Returns synchronized_pool_resource backed by new_delete_resource
    // Per D-03: static local inside inline function (not header-local static)
    // This avoids ODR violations across DSO boundaries
    inline std::pmr::memory_resource* default_memory_resource() {
        static std::pmr::synchronized_pool_resource pool{
            std::pmr::new_delete_resource()
        };
        return &pool;
    }

    // tda_memory_pool — convenience wrapper for TDA workloads
    // TDA allocations are typically short-lived (filtration construction)
    // and numerous (simplex bookkeeping)
    class tda_memory_pool {
    public:
        explicit tda_memory_pool(std::pmr::memory_resource* upstream =
            std::pmr::new_delete_resource())
            : pool_(upstream) {}

        std::pmr::memory_resource* resource() { return &pool_; }
        const std::pmr::memory_resource* resource() const { return &pool_; }

    private:
        std::pmr::synchronized_pool_resource pool_;
    };

    // For Phase 2+: construction-phase allocations use monotonic_buffer_resource
    // for maximum performance (no deallocation until reset)
    using construction_memory = std::pmr::monotonic_buffer_resource;

} // namespace ctopo::v1
