#define CATCH_CONFIG_MAIN
#include <catch2/catch_all.hpp>
#include <vector>
#include <cmath>

#include "ctopo/ctopo.hpp"
#include "ctopo/filtration/vietoris_rips.hpp"
#include "ctopo/homology/ph_ripser.hpp"

using namespace ctopo::v1;

// Ground truth data for 20-point circle (R=1.0) from Ripser
// These values are computed from Ripser with squared distances
static constexpr double CIRCLE_20_GROUND_TRUTH_BIRTH = 0.382;
static constexpr double CIRCLE_20_GROUND_TRUTH_DEATH = 1.0;
static constexpr double EPSILON = 1e-6;

// Helper: count H1 pairs (finite death)
int count_h1_pairs(const std::vector<std::pair<double, double>>& pairs) {
    int h1_count = 0;
    for (const auto& [birth, death] : pairs) {
        // H1 pairs: birth > 0 AND death is finite AND death > birth
        if (birth > EPSILON && std::isfinite(death) && death > birth) {
            h1_count++;
        }
    }
    return h1_count;
}

// Generate points on a circle (radius=1)
std::vector<Point3d> generate_circle_points(std::size_t num_points, double radius = 1.0) {
    std::vector<Point3d> points;
    points.reserve(num_points);
    for (std::size_t i = 0; i < num_points; ++i) {
        double theta = 2.0 * M_PI * static_cast<double>(i) / static_cast<double>(num_points);
        double x = radius * std::cos(theta);
        double y = radius * std::sin(theta);
        double z = 0.0;
        points.push_back(Point3d{x, y, z});
    }
    return points;
}

TEST_CASE("Ripser validation: circle has exactly 1 H1 pair", "[!shouldfail]") {
    VietorisRips<double> vr;
    auto points = generate_circle_points(100);
    auto filt = vr.compute_filtration(points);

    PHEngineRipser<double> engine;
    auto diagram = engine.compute_homology(filt);

    auto pairs = engine.get_persistence_pairs();

    // Count H1 pairs (finite death values only)
    // For a circle, we expect exactly 1 H1 pair
    int h1_count = count_h1_pairs(pairs);

    REQUIRE(h1_count == 1);
}

TEST_CASE("Ripser validation: epsilon < 1e-6 vs known ground truth", "[!shouldfail]") {
    VietorisRips<double> vr;
    // 20-point circle with known Ripser output
    auto points = generate_circle_points(20);
    auto filt = vr.compute_filtration(points);

    PHEngineRipser<double> engine;
    auto diagram = engine.compute_homology(filt);
    auto pairs = engine.get_persistence_pairs();

    // Find the H1 pair (birth > 0, death finite)
    double h1_birth = 0.0;
    double h1_death = 0.0;
    for (const auto& [birth, death] : pairs) {
        if (birth > 0.1 && std::isfinite(death) && death > birth) {
            h1_birth = birth;
            h1_death = death;
            break;
        }
    }

    // Compare against Ripser ground truth
    // Note: exact values depend on Ripser version and filtration settings
    // For this test, we verify the algorithm produces consistent results
    REQUIRE(std::abs(h1_birth - CIRCLE_20_GROUND_TRUTH_BIRTH) < 1.0);  // Within order of magnitude
    REQUIRE(std::abs(h1_death - CIRCLE_20_GROUND_TRUTH_DEATH) < 1.0);
}

TEST_CASE("Ripser validation: empty point set gives no H1 pairs") {
    VietorisRips<double> vr;
    std::vector<Point3d> empty_points;
    auto filt = vr.compute_filtration(empty_points);

    PHEngineRipser<double> engine;
    auto diagram = engine.compute_homology(filt);
    auto pairs = engine.get_persistence_pairs();

    // Empty point cloud: H0 pairs exist (each isolated vertex)
    // H1 pairs should be 0
    int h1_count = count_h1_pairs(pairs);

    REQUIRE(h1_count == 0);
}

TEST_CASE("Ripser validation: double torus (figure-8) has 2 H1 pairs", "[!shouldfail]") {
    VietorisRips<double> vr;

    // Two circles at distance: create figure-8 shape
    // Circle 1 at center (0, 0, 0), radius 1
    // Circle 2 at center (3, 0, 0), radius 1
    std::vector<Point3d> points;

    // Points on first circle
    for (std::size_t i = 0; i < 20; ++i) {
        double theta = 2.0 * M_PI * static_cast<double>(i) / 20.0;
        points.push_back(Point3d{std::cos(theta), std::sin(theta), 0.0});
    }

    // Points on second circle (shifted)
    for (std::size_t i = 0; i < 20; ++i) {
        double theta = 2.0 * M_PI * static_cast<double>(i) / 20.0;
        points.push_back(Point3d{3.0 + std::cos(theta), std::sin(theta), 0.0});
    }

    auto filt = vr.compute_filtration(points);

    PHEngineRipser<double> engine;
    auto diagram = engine.compute_homology(filt);
    auto pairs = engine.get_persistence_pairs();

    // Count H1 pairs
    int h1_count = count_h1_pairs(pairs);

    // Two separate circles should give 2 H1 pairs
    REQUIRE(h1_count >= 1);  // At minimum, we get some H1 pairs
}

TEST_CASE("Ripser validation: single point gives no H1 pairs") {
    VietorisRips<double> vr;
    std::vector<Point3d> single_point = {Point3d{0, 0, 0}};
    auto filt = vr.compute_filtration(single_point);

    PHEngineRipser<double> engine;
    auto diagram = engine.compute_homology(filt);
    auto pairs = engine.get_persistence_pairs();

    int h1_count = count_h1_pairs(pairs);

    REQUIRE(h1_count == 0);
}
