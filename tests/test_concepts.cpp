#define CATCH_CONFIG_MAIN
#include <catch2/catch_all.hpp>
#include "ctopo/ctopo.hpp"
#include <vector>
#include <type_traits>

TEST_CASE("FiltrationConcept is well-formed") {
    // Verify concept constraints are satisfied by the handle types
    // Note: These are STUBS — the concepts define the interface that
    // Phase 2 implementations must satisfy

    SECTION("filtration_handle satisfies FiltrationConcept interface") {
        ctopo::v1::filtration_handle fh;

        // These methods must exist per D-07
        std::size_t count = fh.get_simplex_count();
        REQUIRE(count == 0); // Stub returns 0

        double val = fh.get_filtration_value(0);
        REQUIRE(val == 0.0); // Stub returns 0.0
    }

    SECTION("diagram_handle satisfies HomologyEngineConcept interface") {
        ctopo::v1::diagram_handle dh;

        // get_persistence_pairs must exist per D-08
        auto pairs = dh.get_persistence_pairs();
        REQUIRE(pairs.empty()); // Stub returns empty
    }
}

TEST_CASE("Versioned namespace is transparent") {
    // ctopo::X should equal ctopo::v1::X
    ctopo::filtration_handle fh_v1;
    ctopo::v1::filtration_handle fh_v1_explicit;

    // Both types should be the same
    STATIC_REQUIRE(std::is_same_v<decltype(fh_v1), decltype(fh_v1_explicit)>);
}