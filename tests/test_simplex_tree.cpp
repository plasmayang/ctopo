#define CATCH_CONFIG_MAIN
#include <catch2/catch_all.hpp>
#include "ctopo/ctopo.hpp"
#include "ctopo/storage/simplex_tree.hpp"

TEST_CASE("SimplexTree: add_vertex returns sequential ids") {
    using namespace ctopo::v1;

    SimplexTree<double> st;
    simplex_id_t id0 = st.add_vertex(Point3d{0, 0, 0}, 0.0);
    simplex_id_t id1 = st.add_vertex(Point3d{1, 0, 0}, 0.5);
    simplex_id_t id2 = st.add_vertex(Point3d{0, 1, 0}, 1.0);

    REQUIRE(id0 == 0);
    REQUIRE(id1 == 1);
    REQUIRE(id2 == 2);
    REQUIRE(st.get_simplex_count() == 3);
}

TEST_CASE("SimplexTree: add_edge stores correct vertices") {
    using namespace ctopo::v1;

    SimplexTree<double> st;
    simplex_id_t v0 = st.add_vertex(Point3d{0, 0, 0}, 0.0);
    simplex_id_t v1 = st.add_vertex(Point3d{1, 0, 0}, 0.0);
    simplex_id_t v2 = st.add_vertex(Point3d{0, 1, 0}, 0.0);

    // Add edges forming triangle: e0(v0,v1), e1(v1,v2), e2(v2,v0)
    simplex_id_t e0 = st.add_edge(v0, v1, 1.0);
    simplex_id_t e1 = st.add_edge(v1, v2, 1.5);
    simplex_id_t e2 = st.add_edge(v2, v0, 2.0);

    REQUIRE(st.by_dimension(1).size() == 3);

    // Verify edge vertices (edge is unordered, so check both orderings)
    auto ev0 = st.get_simplex_vertices(e0);
    REQUIRE(ev0.size() == 2);
    bool correct_order = (ev0[0] == v0 && ev0[1] == v1);
    bool reverse_order = (ev0[0] == v1 && ev0[1] == v0);
    bool is_valid_edge = correct_order || reverse_order;
    REQUIRE(is_valid_edge);
}

TEST_CASE("SimplexTree: get_filtration_value returns stored value") {
    using namespace ctopo::v1;

    SimplexTree<double> st;
    st.add_vertex(Point3d{0, 0, 0}, 1.5);
    st.add_vertex(Point3d{1, 0, 0}, 0.8);
    st.add_edge(0, 1, 2.3);

    REQUIRE(st.get_filtration_value(0) == 1.5);
    REQUIRE(st.get_filtration_value(1) == 0.8);
    REQUIRE(st.get_filtration_value(2) == 2.3);
}

TEST_CASE("SimplexTree: by_dimension returns correct simplices") {
    using namespace ctopo::v1;

    SimplexTree<double> st;
    st.add_vertex(Point3d{0, 0, 0}, 0.0);
    st.add_vertex(Point3d{1, 0, 0}, 0.0);
    st.add_edge(0, 1, 1.0);

    REQUIRE(st.by_dimension(0).size() == 2);
    REQUIRE(st.by_dimension(1).size() == 1);
    REQUIRE(st.by_dimension(2).size() == 0);
}

TEST_CASE("SimplexTree: duplicate edge throws invalid_argument") {
    using namespace ctopo::v1;

    SimplexTree<double> st;
    st.add_vertex(Point3d{0, 0, 0}, 0.0);
    st.add_vertex(Point3d{1, 0, 0}, 0.0);
    st.add_edge(0, 1, 1.0);

    REQUIRE_THROWS_AS(st.add_edge(0, 1, 1.0), std::invalid_argument);
}

TEST_CASE("SimplexTree: get_simplex_dimension returns correct dimension") {
    using namespace ctopo::v1;

    SimplexTree<double> st;
    simplex_id_t v0 = st.add_vertex(Point3d{0, 0, 0}, 0.0);
    simplex_id_t v1 = st.add_vertex(Point3d{1, 0, 0}, 0.0);
    simplex_id_t e0 = st.add_edge(v0, v1, 1.0);

    REQUIRE(st.get_simplex_dimension(v0) == 0);
    REQUIRE(st.get_simplex_dimension(v1) == 0);
    REQUIRE(st.get_simplex_dimension(e0) == 1);
}

TEST_CASE("SimplexTree: out_of_range on bad simplex id") {
    using namespace ctopo::v1;

    SimplexTree<double> st;
    st.add_vertex(Point3d{0, 0, 0}, 0.0);

    REQUIRE_THROWS_AS(st.get_filtration_value(99), std::out_of_range);
    REQUIRE_THROWS_AS(st.get_simplex_vertices(99), std::out_of_range);
}
