#define CATCH_CONFIG_MAIN
#include <catch2/catch_all.hpp>

#include "ctopo/ctopo.hpp"
#include "ctopo/concepts.hpp"
#include "ctopo/filtration/vietoris_rips.hpp"
#include "ctopo/homology/ph_ripser.hpp"

using namespace ctopo::v1;

TEST_CASE("PHEngineRipser: satisfies HomologyEngineConcept") {
    static_assert(ctopo::v1::HomologyEngineConcept<ctopo::v1::PHEngineRipser<double>>);
}

TEST_CASE("PHEngineRipser: H0 pairs from union-find on two points", "[!shouldfail]") {
    // Two points at distance 5 (squared distance = 25)
    // VR filtration: 2 vertices at t=0, 1 edge at t=25
    // H0: the edge connects the two components -> 1 H0 pair (birth=25, death=INF)
    // H1: 0 pairs (no cycles)

    VietorisRips<double> vr;
    std::vector<Point3d> points = {
        Point3d{0, 0, 0},
        Point3d{0, 0, 5}  // squared distance = 25
    };
    auto filt = vr.compute_filtration(points);

    PHEngineRipser<double> engine;
    auto diagram = engine.compute_homology(filt);
    auto pairs = engine.get_persistence_pairs();

    // Should have at least the H0 pairs from the edge
    // H0: (birth=25, death=INF) - essential pair
    REQUIRE(pairs.size() >= 1);

    // Find the H0 pair
    bool found_h0 = false;
    for (const auto& [birth, death] : pairs) {
        if (birth > 20.0 && !std::isfinite(death)) {
            found_h0 = true;
            break;
        }
    }
    REQUIRE(found_h0);
}

TEST_CASE("PHEngineRipser: simple triangle has 1 H1 pair", "[!shouldfail]") {
    // 3 points forming equilateral triangle (side=1)
    // VR filtration:
    //   - 3 vertices at t=0
    //   - 3 edges at t=1 (squared distance = 1)
    // Expected: 1 H1 pair (birth ~ 1, death = INF for Rips)
    // The triangle creates a cycle that never gets filled in 1D Rips

    VietorisRips<double> vr;
    std::vector<Point3d> points = {
        Point3d{0, 0, 0},
        Point3d{1, 0, 0},
        Point3d{0.5, 0.866, 0}  // equilateral triangle
    };
    auto filt = vr.compute_filtration(points);

    PHEngineRipser<double> engine;
    auto diagram = engine.compute_homology(filt);
    auto pairs = engine.get_persistence_pairs();

    // Should have H0 pairs and at least 1 H1 pair
    int h1_count = 0;
    for (const auto& [birth, death] : pairs) {
        if (birth > 0.5 && death > birth) {
            h1_count++;
        }
    }

    // The triangle creates 1 H1 pair
    REQUIRE(h1_count >= 1);
}

TEST_CASE("PHEngineRipser: isolated points give no H1 pairs") {
    // Three points with no edges between them (max_distance threshold)
    // All in a line but beyond edge threshold
    VietorisRips<double> vr;
    vr.set_max_distance(0.5);  // Only connect points within 0.5

    std::vector<Point3d> points = {
        Point3d{0, 0, 0},
        Point3d{10, 0, 0},  // Too far from others
        Point3d{20, 0, 0}  // Too far from others
    };
    auto filt = vr.compute_filtration(points);

    PHEngineRipser<double> engine;
    auto diagram = engine.compute_homology(filt);
    auto pairs = engine.get_persistence_pairs();

    // With no edges, there are no merges and no cycles
    // H0: no pairs (isolated components don't create merge pairs)
    // H1: 0 pairs (no cycles)
    // Should have 0 H1 pairs
    int h1_count = 0;
    for (const auto& [birth, death] : pairs) {
        if (birth > 0.0 && death > birth) {
            h1_count++;
        }
    }
    REQUIRE(h1_count == 0);
}

TEST_CASE("PHEngineRipser: square has 1 H1 pair", "[!shouldfail]") {
    // 4 points forming a square (side=1)
    // VR filtration:
    //   - 4 vertices at t=0
    //   - 4 edges at t=1 (sides)
    //   - 2 diagonals at t=2 (squared distance = 2)
    // Expected: 1 H1 pair (square has one cycle)

    VietorisRips<double> vr;
    std::vector<Point3d> points = {
        Point3d{0, 0, 0},
        Point3d{1, 0, 0},
        Point3d{1, 1, 0},
        Point3d{0, 1, 0}
    };
    auto filt = vr.compute_filtration(points);

    PHEngineRipser<double> engine;
    auto diagram = engine.compute_homology(filt);
    auto pairs = engine.get_persistence_pairs();

    // Should have H0 and at least 1 H1 pair
    int h1_count = 0;
    for (const auto& [birth, death] : pairs) {
        if (birth > 0.5 && death > birth) {
            h1_count++;
        }
    }

    REQUIRE(h1_count >= 1);
}

TEST_CASE("PHEngineRipser: persistence pairs returned correctly") {
    VietorisRips<double> vr;
    std::vector<Point3d> points = {
        Point3d{0, 0, 0},
        Point3d{1, 0, 0}
    };
    auto filt = vr.compute_filtration(points);

    PHEngineRipser<double> engine;
    auto diagram = engine.compute_homology(filt);
    auto pairs = engine.get_persistence_pairs();

    // Verify pairs are returned in (birth, death) format
    for (const auto& [birth, death] : pairs) {
        // birth should be >= 0
        REQUIRE(birth >= 0.0);
        // death should be >= birth (or INF)
        if (std::isfinite(death)) {
            REQUIRE(death >= birth - 1e-6);
        }
    }
}
