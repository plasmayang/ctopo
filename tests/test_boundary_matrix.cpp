#define CATCH_CONFIG_MAIN
#include <catch2/catch_all.hpp>
#include "ctopo/ctopo.hpp"
#include "ctopo/storage/simplex_tree.hpp"
#include "ctopo/storage/boundary_matrix.hpp"

TEST_CASE("BoundaryMatrix: construct from SimplexTree") {
    using namespace ctopo::v1;

    SimplexTree<double> st;
    st.add_vertex(Point3d{0, 0, 0}, 0.0);
    st.add_vertex(Point3d{1, 0, 0}, 0.0);
    st.add_edge(0, 1, 1.0);

    BoundaryMatrix<double> bm(&st);

    REQUIRE(bm.num_columns() >= 1);
}

TEST_CASE("BoundaryMatrix: add_column stores entries") {
    using namespace ctopo::v1;

    SimplexTree<double> st;
    st.add_vertex(Point3d{0, 0, 0}, 0.0);
    st.add_vertex(Point3d{1, 0, 0}, 0.0);

    BoundaryMatrix<double> bm(&st);

    std::vector<std::pair<simplex_id_t, double>> empty_entries;
    bm.add_column(0, empty_entries);

    std::vector<std::pair<simplex_id_t, double>> edge_entries = {{0, 1.0}, {1, 1.0}};
    bm.add_column(1, edge_entries);

    auto col1 = bm.get_column(1);
    REQUIRE(col1.size() == 2);
}

TEST_CASE("BoundaryMatrix: CSR storage — no dense explosion") {
    using namespace ctopo::v1;

    SimplexTree<double> st;

    // Build 100 vertices
    for (int i = 0; i < 100; ++i) {
        st.add_vertex(Point3d{static_cast<double>(i), 0, 0}, 0.0);
    }

    // Add edges (boundary of edges are 2 vertices each = 2 entries per column)
    for (int i = 0; i < 99; ++i) {
        st.add_edge(i, i + 1, 1.0);
    }

    BoundaryMatrix<double> bm(&st);

    // Add columns for all simplices
    // Vertices have empty boundary (dim 0)
    std::vector<std::pair<simplex_id_t, double>> empty_entries;
    for (simplex_id_t i = 0; i < 100; ++i) {
        bm.add_column(i, empty_entries);
    }
    // Edges have 2 boundary entries each
    for (simplex_id_t i = 100; i < 199; ++i) {
        simplex_id_t v0 = i - 100;
        simplex_id_t v1 = v0 + 1;
        std::vector<std::pair<simplex_id_t, double>> entries = {{v0, 1.0}, {v1, 1.0}};
        bm.add_column(i, entries);
    }

    // Verify CSR: each edge column has only 2 entries, not 199
    for (simplex_id_t i = 100; i < 199; ++i) {
        auto col = bm.get_column(i);
        REQUIRE(col.size() == 2);  // Sparse — only 2 boundary entries
    }
}

TEST_CASE("BoundaryMatrix: zap_row clears entries") {
    using namespace ctopo::v1;

    SimplexTree<double> st;
    st.add_vertex(Point3d{0, 0, 0}, 0.0);
    st.add_vertex(Point3d{1, 0, 0}, 0.0);

    BoundaryMatrix<double> bm(&st);

    std::vector<std::pair<simplex_id_t, double>> empty_entries;
    bm.add_column(0, empty_entries);

    std::vector<std::pair<simplex_id_t, double>> edge_entries = {{0, 1.0}, {1, 1.0}};
    bm.add_column(1, edge_entries);

    // Zap row 0
    bm.zap_row(0);

    auto col1 = bm.get_column(1);
    // Row 0 should be removed
    bool has_row_0 = false;
    for (const auto& [row, val] : col1) {
        if (row == 0) has_row_0 = true;
    }
    REQUIRE_FALSE(has_row_0);
}

TEST_CASE("BoundaryMatrix: num_rows computes correctly") {
    using namespace ctopo::v1;

    SimplexTree<double> st;
    st.add_vertex(Point3d{0, 0, 0}, 0.0);
    st.add_vertex(Point3d{1, 0, 0}, 0.0);

    BoundaryMatrix<double> bm(&st);

    std::vector<std::pair<simplex_id_t, double>> empty_entries;
    bm.add_column(0, empty_entries);

    std::vector<std::pair<simplex_id_t, double>> edge_entries = {{0, 1.0}, {1, 1.0}};
    bm.add_column(1, edge_entries);

    REQUIRE(bm.num_rows() == 2);
}

TEST_CASE("BoundaryMatrix: get_filtration_value returns stored value") {
    using namespace ctopo::v1;

    SimplexTree<double> st;
    st.add_vertex(Point3d{0, 0, 0}, 1.5);

    BoundaryMatrix<double> bm(&st);

    std::vector<std::pair<simplex_id_t, double>> empty_entries;
    bm.add_column(0, empty_entries);

    REQUIRE(bm.get_filtration_value(0) == 1.5);
}
