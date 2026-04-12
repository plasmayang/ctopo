#define CATCH_CONFIG_MAIN
#include <catch2/catch_all.hpp>

#include "ctopo/ctopo.hpp"
#include "ctopo/storage/persistence_diagram.hpp"

using namespace ctopo::v1;

TEST_CASE("PersistenceDiagram: add and retrieve pairs") {
    PersistenceDiagram pd;

    pd.add_pair(0.5, 1.0, 1);
    REQUIRE(pd.size() == 1);

    auto pairs = pd.get_pairs();
    REQUIRE(pairs.size() == 1);
    REQUIRE(pairs[0].birth == 0.5);
    REQUIRE(pairs[0].death == 1.0);
    REQUIRE(pairs[0].dimension == 1);
}

TEST_CASE("PersistenceDiagram: get_by_dimension filters correctly") {
    PersistenceDiagram pd;

    pd.add_pair(0.0, 1.0, 0);   // H0 pair
    pd.add_pair(0.5, 2.0, 1);   // H1 pair
    pd.add_pair(1.0, 3.0, 1);   // H1 pair

    REQUIRE(pd.size() == 3);

    auto h0_pairs = pd.get_by_dimension(0);
    REQUIRE(h0_pairs.size() == 1);
    REQUIRE(h0_pairs[0].birth == 0.0);

    auto h1_pairs = pd.get_by_dimension(1);
    REQUIRE(h1_pairs.size() == 2);
}

TEST_CASE("PersistenceDiagram: get_persistence_pairs compatibility shim") {
    PersistenceDiagram pd;

    pd.add_pair(0.5, 1.0, 1);
    pd.add_pair(0.3, 0.8, 0);

    auto compat_pairs = pd.get_persistence_pairs();
    REQUIRE(compat_pairs.size() == 2);

    // Check first pair
    REQUIRE(compat_pairs[0].first == 0.5);
    REQUIRE(compat_pairs[0].second == 1.0);
}

TEST_CASE("PersistenceDiagram: total_persistence sums finite pairs") {
    PersistenceDiagram pd;

    pd.add_pair(0.0, 1.0, 0);   // finite, contributes 1.0
    pd.add_pair(0.5, 2.0, 1);   // finite, contributes 1.5
    pd.add_pair(0.2, std::numeric_limits<double>::infinity(), 0);  // essential, contributes 0

    double total = pd.total_persistence();
    REQUIRE(std::abs(total - 2.5) < 1e-6);
}

TEST_CASE("PersistenceDiagram: empty diagram has zero size") {
    PersistenceDiagram pd;
    REQUIRE(pd.size() == 0);
    REQUIRE(pd.get_pairs().empty());
}

TEST_CASE("PersistenceDiagram: multiple dimensions tracked correctly") {
    PersistenceDiagram pd;

    pd.add_pair(0.0, 1.0, 0);
    pd.add_pair(0.1, 2.0, 1);
    pd.add_pair(0.2, 3.0, 2);
    pd.add_pair(0.3, 4.0, 1);

    REQUIRE(pd.size() == 4);

    auto dim0 = pd.get_by_dimension(0);
    auto dim1 = pd.get_by_dimension(1);
    auto dim2 = pd.get_by_dimension(2);
    auto dim3 = pd.get_by_dimension(3);

    REQUIRE(dim0.size() == 1);
    REQUIRE(dim1.size() == 2);
    REQUIRE(dim2.size() == 1);
    REQUIRE(dim3.size() == 0);
}

TEST_CASE("PersistenceDiagram: essential pairs (death = INF) handled") {
    PersistenceDiagram pd;

    pd.add_pair(0.5, std::numeric_limits<double>::infinity(), 0);

    auto pairs = pd.get_pairs();
    REQUIRE(pairs.size() == 1);
    REQUIRE(std::isinf(pairs[0].death));
    REQUIRE(pairs[0].birth == 0.5);

    // total_persistence should not include infinite pairs
    double total = pd.total_persistence();
    REQUIRE(std::abs(total - 0.0) < 1e-6);
}
