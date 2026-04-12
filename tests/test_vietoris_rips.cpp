#define CATCH_CONFIG_MAIN
#include <catch2/catch_all.hpp>
#include "ctopo/ctopo.hpp"
#include "ctopo/filtration/vietoris_rips.hpp"

TEST_CASE("VietorisRips: single point gives 0 simplices beyond vertex") {
    using namespace ctopo::v1;

    VietorisRips<double> vr;
    std::vector<Point3d> points = {{0, 0, 0}};
    auto handle = vr.compute_filtration(points);

    REQUIRE(handle.get_simplex_count() == 1);  // only the vertex
}

TEST_CASE("VietorisRips: two points create edge with correct filtration") {
    using namespace ctopo::v1;

    VietorisRips<double> vr;
    // Points: (0,0,0) and (3,4,0) — squared distance = 25
    std::vector<Point3d> points = {{0, 0, 0}, {3, 4, 0}};
    auto handle = vr.compute_filtration(points);

    REQUIRE(handle.get_simplex_count() == 3);  // 2 vertices + 1 edge
    // Edge is simplex id 2 (0=vertex0, 1=vertex1, 2=edge)
    REQUIRE(handle.get_filtration_value(2) == 25.0);  // squared distance, no sqrt
}

TEST_CASE("VietorisRips: max_distance filter works") {
    using namespace ctopo::v1;

    VietorisRips<double> vr;
    vr.set_max_distance(15.0);  // threshold = 15, threshold^2 = 225

    // Three points on a line: (0,0,0), (10,0,0), (20,0,0)
    // Edges: (0,1) = 100, (0,2) = 400, (1,2) = 100
    // With threshold 15: threshold^2 = 225
    // So (0,1) included (100 <= 225), (0,2) excluded (400 > 225), (1,2) excluded (100 <= 225 actually)
    // Wait, distance between (10,0,0) and (20,0,0) is 10, squared = 100 <= 225, so included
    // Let me recalculate: (0,0,0) to (10,0,0) = 100, (10,0,0) to (20,0,0) = 100
    // So both edges should be included. Threshold test is weak here.
    // Let me use (0,0,0), (16,0,0), (32,0,0) for clearer test
    std::vector<Point3d> points = {{0, 0, 0}, {16, 0, 0}, {32, 0, 0}};
    auto handle = vr.compute_filtration(points);

    // Expected: 3 vertices + 2 edges = 5 simplices
    // (0,1) = 256 > 225 excluded, (1,2) = 256 > 225 excluded
    // Actually wait: 16^2 = 256, 32^2 = 1024
    // (0,1) = 256 > 225 -> excluded
    // (1,2) = 256 > 225 -> excluded
    // So only 3 vertices
    REQUIRE(handle.get_simplex_count() == 3);
}

TEST_CASE("VietorisRips: FiltrationConcept satisfied") {
    using namespace ctopo::v1;
    // Compile-time check that VietorisRips<double> satisfies FiltrationConcept
    static_assert(FiltrationConcept<VietorisRips<double>>);
}

TEST_CASE("VietorisRips: three points triangle creates 3 edges") {
    using namespace ctopo::v1;

    VietorisRips<double> vr;
    // Right triangle with exact integer squared distances (3-4-5)
    std::vector<Point3d> points = {{0, 0, 0}, {3, 0, 0}, {0, 4, 0}};
    auto handle = vr.compute_filtration(points);

    // Expected: 3 vertices + 3 edges = 6 simplices
    REQUIRE(handle.get_simplex_count() == 6);
    // Edge 0-1: squared distance = 9
    REQUIRE(handle.get_filtration_value(3) == 9.0);
    // Edge 0-2: squared distance = 16
    REQUIRE(handle.get_filtration_value(4) == 16.0);
    // Edge 1-2: squared distance = 25
    REQUIRE(handle.get_filtration_value(5) == 25.0);
}

TEST_CASE("VietorisRips: empty point cloud") {
    using namespace ctopo::v1;

    VietorisRips<double> vr;
    std::vector<Point3d> points = {};
    auto handle = vr.compute_filtration(points);

    REQUIRE(handle.get_simplex_count() == 0);
}