#include <algorithm>
#include <memory>
#include <optional>
#include <random>
#include <stdexcept>
#include <vector>

#include "ads/graph.hpp"
#include "ads/graph_algorithms.hpp"
#include "test_framework.hpp"

namespace {

using ads::Arc;
using ads::Graph;
using ads::Vertex;
using ads::Weight;

std::unique_ptr<Graph> make(bool matrix, std::size_t n, bool directed) {
    if (matrix) {
        return std::make_unique<ads::AdjacencyMatrixGraph>(n, directed);
    }
    return std::make_unique<ads::AdjacencyListGraph>(n, directed);
}

std::vector<Vertex> sorted(std::vector<Vertex> v) {
    std::sort(v.begin(), v.end());
    return v;
}

using Vertices = std::vector<Vertex>;

void check_directed_queries(bool matrix) {
    auto g = make(matrix, 5, true);
    CHECK(g->directed());
    CHECK_EQ(g->vertex_count(), 5);
    CHECK(g->add_edge(0, 1));
    CHECK(g->add_edge(0, 2));
    CHECK(g->add_edge(1, 2));
    CHECK(g->add_edge(3, 0));
    CHECK(g->add_edge(2, 2));   // self-loop
    CHECK(!g->add_edge(0, 1));  // duplicate: no new edge
    CHECK_EQ(g->edge_count(), 5);

    CHECK(g->has_edge(0, 1));
    CHECK(!g->has_edge(1, 0));  // direction matters
    CHECK_EQ(g->out_degree(0), 2);
    CHECK_EQ(g->in_degree(0), 1);
    CHECK_EQ(g->in_degree(2), 3);   // from 0, 1 and the loop
    CHECK_EQ(g->out_degree(2), 1);
    CHECK_EQ(g->degree(2), 4);      // in + out
    CHECK_EQ(g->out_degree(4), 0);
    CHECK_EQ(g->in_degree(4), 0);
    CHECK((sorted(g->out_neighbors(0)) == Vertices{1, 2}));
    CHECK((sorted(g->in_neighbors(2)) == Vertices{0, 1, 2}));
    CHECK((sorted(g->in_neighbors(0)) == Vertices{3}));

    CHECK(g->remove_edge(0, 1));
    CHECK(!g->remove_edge(0, 1));
    CHECK(!g->has_edge(0, 1));
    CHECK_EQ(g->out_degree(0), 1);
    CHECK_EQ(g->in_degree(1), 0);
    CHECK_EQ(g->edge_count(), 4);
}

void check_undirected_queries(bool matrix) {
    auto g = make(matrix, 4, false);
    CHECK(!g->directed());
    CHECK(g->add_edge(0, 1, 7));
    CHECK(g->add_edge(2, 1));
    CHECK(g->add_edge(3, 3));       // self-loop
    CHECK(!g->add_edge(1, 0, 9));   // same edge, other orientation: weight update
    CHECK_EQ(g->edge_count(), 3);

    CHECK(g->has_edge(1, 0));
    CHECK(g->has_edge(0, 1));
    CHECK_EQ(g->edge_weight(0, 1).value(), 9);
    CHECK_EQ(g->edge_weight(1, 0).value(), 9);
    CHECK(!g->edge_weight(0, 2).has_value());
    CHECK_EQ(g->degree(1), 2);
    CHECK_EQ(g->degree(0), 1);
    CHECK_EQ(g->degree(3), 2);  // a self-loop counts twice
    CHECK_EQ(g->out_degree(1), g->in_degree(1));
    CHECK((sorted(g->out_neighbors(1)) == Vertices{0, 2}));
    CHECK((sorted(g->in_neighbors(1)) == Vertices{0, 2}));

    CHECK(g->remove_edge(1, 0));  // either orientation removes it
    CHECK(!g->has_edge(0, 1));
    CHECK_EQ(g->degree(1), 1);
    CHECK_EQ(g->edge_count(), 2);
    CHECK(g->remove_edge(3, 3));
    CHECK_EQ(g->degree(3), 0);
}

void check_errors(bool matrix) {
    auto g = make(matrix, 3, true);
    CHECK_THROWS_AS(g->add_edge(0, 3), std::out_of_range);
    CHECK_THROWS_AS(g->add_edge(3, 0), std::out_of_range);
    CHECK_THROWS_AS(g->has_edge(0, 7), std::out_of_range);
    CHECK_THROWS_AS(g->out_degree(3), std::out_of_range);
    CHECK_THROWS_AS(g->in_neighbors(3), std::out_of_range);
    CHECK_THROWS_AS(g->remove_edge(5, 0), std::out_of_range);
    CHECK_EQ(g->edge_count(), 0);

    auto empty = make(matrix, 0, false);
    CHECK_EQ(empty->vertex_count(), 0);
    CHECK_THROWS_AS(empty->degree(0), std::out_of_range);
}

}  // namespace

TEST_CASE(matrix_graph_directed_queries) { check_directed_queries(true); }
TEST_CASE(list_graph_directed_queries) { check_directed_queries(false); }
TEST_CASE(matrix_graph_undirected_queries) { check_undirected_queries(true); }
TEST_CASE(list_graph_undirected_queries) { check_undirected_queries(false); }
TEST_CASE(matrix_graph_rejects_invalid_vertices) { check_errors(true); }
TEST_CASE(list_graph_rejects_invalid_vertices) { check_errors(false); }

TEST_CASE(both_representations_agree_under_random_edits) {
    std::mt19937 rng(9);
    for (const bool directed : {true, false}) {
        constexpr std::size_t n = 12;
        ads::AdjacencyMatrixGraph matrix(n, directed);
        ads::AdjacencyListGraph list(n, directed);
        for (int step = 0; step < 3000; ++step) {
            const Vertex u = rng() % n;
            const Vertex v = rng() % n;
            const Weight w = static_cast<Weight>(rng() % 20);
            if (rng() % 3 == 0) {
                CHECK_EQ(matrix.remove_edge(u, v), list.remove_edge(u, v));
            } else {
                CHECK_EQ(matrix.add_edge(u, v, w), list.add_edge(u, v, w));
            }
            CHECK_EQ(matrix.edge_count(), list.edge_count());
        }
        for (Vertex v = 0; v < n; ++v) {
            CHECK_EQ(matrix.out_degree(v), list.out_degree(v));
            CHECK_EQ(matrix.in_degree(v), list.in_degree(v));
            CHECK_EQ(matrix.degree(v), list.degree(v));
            CHECK((sorted(matrix.in_neighbors(v)) == sorted(list.in_neighbors(v))));
            auto a = matrix.out_arcs(v);
            auto b = list.out_arcs(v);
            auto by_target = [](const Arc& x, const Arc& y) { return x.to < y.to; };
            std::sort(a.begin(), a.end(), by_target);
            std::sort(b.begin(), b.end(), by_target);
            CHECK(a == b);
            for (Vertex u = 0; u < n; ++u) {
                CHECK(matrix.edge_weight(v, u) == list.edge_weight(v, u));
            }
        }
    }
}
