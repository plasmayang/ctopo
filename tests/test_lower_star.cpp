#define CATCH_CONFIG_MAIN
#include <catch2/catch_all.hpp>
#include "ctopo/ctopo.hpp"
#include "ctopo/filtration/lower_star.hpp"

TEST_CASE("LowerStar: single vertex with value 1.5") {
    using namespace ctopo::v1;

    LowerStar<double> ls;
    std::vector<Point3d> points = {{0, 0, 0}};
    std::vector<double> vertex_values = {1.5};
    auto handle = ls.compute_filtration(points, vertex_values);

    REQUIRE(handle.get_simplex_count() == 1);
    REQUIRE(handle.get_filtration_value(0) == 1.5);
}

TEST_CASE("LowerStar: edge takes max of vertex values") {
    using namespace ctopo::v1;

    LowerStar<double> ls;
    std::vector<Point3d> points = {{0, 0, 0}, {1, 1, 1}};
    std::vector<double> vertex_values = {1.0, 3.0};
    auto handle = ls.compute_filtration(points, vertex_values);

    // Expected: 2 vertices + 1 edge = 3 simplices
    REQUIRE(handle.get_simplex_count() == 3);
    // Edge filtration value = max(1.0, 3.0) = 3.0
    REQUIRE(handle.get_filtration_value(2) == 3.0);  // edge is simplex id 2
}

TEST_CASE("LowerStar: face takes max of 3 vertex values") {
    using namespace ctopo::v1;

    LowerStar<double> ls;
    // Set mesh with 1 triangle (0,1,2)
    std::vector<std::array<simplex_id_t, 3>> triangles = {{{0, 1, 2}}};
    ls.set_mesh(triangles);

    std::vector<Point3d> points = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
    std::vector<double> vertex_values = {2.0, 5.0, 3.0};
    auto handle = ls.compute_filtration(points, vertex_values);

    // Expected: 3 vertices + 3 edges + 1 face = 7 simplices
    REQUIRE(handle.get_simplex_count() == 7);
    // Face filtration value = max(2.0, 5.0, 3.0) = 5.0
    REQUIRE(handle.get_filtration_value(6) == 5.0);  // face is simplex id 6
}

TEST_CASE("LowerStar: size mismatch throws invalid_argument") {
    using namespace ctopo::v1;

    LowerStar<double> ls;
    std::vector<Point3d> points = {{0, 0, 0}, {1, 1, 1}};
    std::vector<double> vertex_values = {1.0};  // wrong size!

    REQUIRE_THROWS_AS(ls.compute_filtration(points, vertex_values), std::invalid_argument);
}

TEST_CASE("LowerStar: complete graph mode") {
    using namespace ctopo::v1;

    LowerStar<double> ls;
    // No mesh set -> complete graph mode
    std::vector<Point3d> points = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
    std::vector<double> vertex_values = {1.0, 2.0, 3.0};
    auto handle = ls.compute_filtration(points, vertex_values);

    // Expected: 3 vertices + 3 edges (complete graph K3) = 6 simplices
    REQUIRE(handle.get_simplex_count() == 6);
    // Edges: (0,1) max=2, (0,2) max=3, (1,2) max=3
    REQUIRE(handle.get_filtration_value(3) == 2.0);  // edge 0-1
    REQUIRE(handle.get_filtration_value(4) == 3.0);  // edge 0-2
    REQUIRE(handle.get_filtration_value(5) == 3.0);  // edge 1-2
}

TEST_CASE("LowerStar: query interface works") {
    using namespace ctopo::v1;

    LowerStar<double> ls;
    std::vector<Point3d> points = {{0, 0, 0}, {1, 1, 1}};
    std::vector<double> vertex_values = {0.5, 2.5};
    auto handle = ls.compute_filtration(points, vertex_values);

    // Test both query methods
    REQUIRE(handle.get_simplex_count() == 3);
    REQUIRE(handle.get_filtration_value(0) == 0.5);
    REQUIRE(handle.get_filtration_value(1) == 2.5);
    REQUIRE(handle.get_filtration_value(2) == 2.5);  // edge max
}