#define CATCH_CONFIG_MAIN
#include <catch2/catch_all.hpp>
#include "ctopo/ctopo.hpp"

TEST_CASE("std::pmr memory infrastructure") {
    using namespace ctopo::v1;

    SECTION("default_memory_resource returns non-null") {
        std::pmr::memory_resource* res = default_memory_resource();
        REQUIRE(res != nullptr);
    }

    SECTION("default_memory_resource can allocate") {
        std::pmr::memory_resource* res = default_memory_resource();
        void* ptr = res->allocate(1024, alignof(double));
        REQUIRE(ptr != nullptr);
        res->deallocate(ptr, 1024, alignof(double));
    }

    SECTION("tda_memory_pool provides memory_resource") {
        tda_memory_pool pool;
        std::pmr::memory_resource* res = pool.resource();
        REQUIRE(res != nullptr);

        void* ptr = res->allocate(256);
        REQUIRE(ptr != nullptr);
        res->deallocate(ptr, 256);
    }

    SECTION("construction_memory alias exists") {
        // Phase 2+ will use monotonic_buffer_resource via this alias
        static_assert(std::is_same_v<construction_memory, std::pmr::monotonic_buffer_resource>);
    }
}