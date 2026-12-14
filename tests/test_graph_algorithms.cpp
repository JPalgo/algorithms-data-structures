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

using ads::Graph;
using ads::Vertex;
using ads::Weight;
using Vertices = std::vector<Vertex>;

std::unique_ptr<Graph> make(bool matrix, std::size_t n, bool directed) {
    if (matrix) {
        return std::make_unique<ads::AdjacencyMatrixGraph>(n, directed);
    }
    return std::make_unique<ads::AdjacencyListGraph>(n, directed);
}

struct Edge {
    Vertex from;
    Vertex to;
    Weight weight;
};

// Edges are added in ascending order of (from, to), so both representations
// enumerate neighbours in the same order and traversal orders are comparable.
std::unique_ptr<Graph> build(bool matrix, std::size_t n, bool directed, std::vector<Edge> edges) {
    std::sort(edges.begin(), edges.end(), [](const Edge& a, const Edge& b) {
        return a.from != b.from ? a.from < b.from : a.to < b.to;
    });
    auto g = make(matrix, n, directed);
    for (const Edge& e : edges) {
        g->add_edge(e.from, e.to, e.weight);
    }
    return g;
}

void check_bfs(bool matrix) {
    //   0 -> 1 -> 3 -> 4      5 is not reachable from 0
    //   0 -> 2 -> 3           5 -> 0
    auto g = build(matrix, 6, true, {{0, 1, 1}, {0, 2, 1}, {1, 3, 1}, {2, 3, 1}, {3, 4, 1}, {5, 0, 1}});
    const ads::BfsResult r = ads::bfs(*g, 0);
    CHECK((r.order == Vertices{0, 1, 2, 3, 4}));
    CHECK_EQ(r.hops[0], 0);
    CHECK_EQ(r.hops[3], 2);
    CHECK_EQ(r.hops[4], 3);
    CHECK_EQ(r.hops[5], ads::no_vertex);
    CHECK_EQ(r.parent[0], ads::no_vertex);
    CHECK_EQ(r.parent[3], 1);  // discovered first through vertex 1
    CHECK_EQ(r.parent[4], 3);
    CHECK_THROWS_AS(ads::bfs(*g, 6), std::out_of_range);
}

void check_dfs(bool matrix) {
    //   0 -> 1 -> 3        2 -> 3
    //   0 -> 2             4 is isolated
    auto g = build(matrix, 5, true, {{0, 1, 1}, {0, 2, 1}, {1, 3, 1}, {2, 3, 1}});
    const ads::DfsResult from0 = ads::dfs(*g, 0);
    CHECK((from0.preorder == Vertices{0, 1, 3, 2}));
    CHECK((from0.postorder == Vertices{3, 1, 2, 0}));
    CHECK_EQ(from0.parent[3], 1);
    CHECK_EQ(from0.parent[2], 0);
    CHECK_EQ(from0.parent[4], ads::no_vertex);

    const ads::DfsResult forest = ads::dfs_forest(*g);
    CHECK((forest.preorder == Vertices{0, 1, 3, 2, 4}));
    CHECK_EQ(forest.postorder.size(), 5);
    CHECK_THROWS_AS(ads::dfs(*g, 5), std::out_of_range);
}

void check_dfs_does_not_overflow_the_call_stack(bool matrix) {
    const std::size_t n = matrix ? 1000 : 200000;  // a 200000 x 200000 matrix would not fit in memory
    auto g = make(matrix, n, true);
    for (Vertex v = 0; v + 1 < n; ++v) {
        g->add_edge(v, v + 1);
    }
    const ads::DfsResult r = ads::dfs(*g, 0);
    CHECK_EQ(r.preorder.size(), n);
    CHECK_EQ(r.postorder.front(), n - 1);  // the deepest vertex finishes first
    CHECK_EQ(r.postorder.back(), 0);
}

bool is_valid_topological_order(const Graph& g, const Vertices& order) {
    if (order.size() != g.vertex_count()) {
        return false;
    }
    std::vector<std::size_t> position(g.vertex_count(), ads::no_vertex);
    for (std::size_t i = 0; i < order.size(); ++i) {
        position[order[i]] = i;
    }
    for (Vertex u = 0; u < g.vertex_count(); ++u) {
        for (Vertex v : g.out_neighbors(u)) {
            if (position[u] >= position[v]) {
                return false;
            }
        }
    }
    return true;
}

void check_topological_sort(bool matrix) {
    auto dag = build(matrix, 6, true, {{5, 2, 1}, {5, 0, 1}, {4, 0, 1}, {4, 1, 1}, {2, 3, 1}, {3, 1, 1}});
    const auto order = ads::topological_sort(*dag);
    CHECK(order.has_value());
    CHECK(is_valid_topological_order(*dag, *order));

    auto cyclic = build(matrix, 4, true, {{0, 1, 1}, {1, 2, 1}, {2, 3, 1}, {3, 1, 1}});
    CHECK(!ads::topological_sort(*cyclic).has_value());

    auto self_loop = build(matrix, 2, true, {{0, 0, 1}});
    CHECK(!ads::topological_sort(*self_loop).has_value());

    auto empty = make(matrix, 0, true);
    CHECK(ads::topological_sort(*empty).value().empty());

    auto undirected = make(matrix, 3, false);
    CHECK_THROWS_AS(ads::topological_sort(*undirected), std::invalid_argument);
}

void check_dijkstra(bool matrix) {
    //  0 -(4)-> 1, 0 -(1)-> 2, 2 -(2)-> 1, 1 -(1)-> 3, 2 -(7)-> 3, 4 unreachable
    auto g = build(matrix, 5, true, {{0, 1, 4}, {0, 2, 1}, {2, 1, 2}, {1, 3, 1}, {2, 3, 7}});
    const ads::ShortestPaths r = ads::dijkstra(*g, 0);
    CHECK_EQ(r.distance[0], 0);
    CHECK_EQ(r.distance[1], 3);
    CHECK_EQ(r.distance[2], 1);
    CHECK_EQ(r.distance[3], 4);
    CHECK_EQ(r.distance[4], ads::infinity);
    CHECK((ads::path_to(r, 3) == Vertices{0, 2, 1, 3}));
    CHECK((ads::path_to(r, 0) == Vertices{0}));
    CHECK(ads::path_to(r, 4).empty());
    CHECK_THROWS_AS(ads::path_to(r, 5), std::out_of_range);
    CHECK_THROWS_AS(ads::dijkstra(*g, 5), std::out_of_range);

    auto negative = build(matrix, 2, true, {{0, 1, -3}});
    CHECK_THROWS_AS(ads::dijkstra(*negative, 0), std::invalid_argument);

    // Path lengths that would reach `infinity` are rejected instead of overflowing.
    constexpr ads::Weight huge = ads::infinity - 1;
    auto fits = build(matrix, 2, true, {{0, 1, huge}});
    CHECK_EQ(ads::dijkstra(*fits, 0).distance[1], huge);
    auto overflowing = build(matrix, 3, true, {{0, 1, huge}, {1, 2, 5}});
    CHECK_THROWS_AS(ads::dijkstra(*overflowing, 0), std::overflow_error);
    auto at_marker = build(matrix, 2, true, {{0, 1, ads::infinity}});
    CHECK_THROWS_AS(ads::dijkstra(*at_marker, 0), std::overflow_error);
}

}  // namespace

TEST_CASE(bfs_on_matrix_graph) { check_bfs(true); }
TEST_CASE(bfs_on_list_graph) { check_bfs(false); }
TEST_CASE(dfs_on_matrix_graph) { check_dfs(true); }
TEST_CASE(dfs_on_list_graph) { check_dfs(false); }
TEST_CASE(dfs_is_iterative_on_matrix_graph) { check_dfs_does_not_overflow_the_call_stack(true); }
TEST_CASE(dfs_is_iterative_on_list_graph) { check_dfs_does_not_overflow_the_call_stack(false); }
TEST_CASE(topological_sort_on_matrix_graph) { check_topological_sort(true); }
TEST_CASE(topological_sort_on_list_graph) { check_topological_sort(false); }
TEST_CASE(dijkstra_on_matrix_graph) { check_dijkstra(true); }
TEST_CASE(dijkstra_on_list_graph) { check_dijkstra(false); }

TEST_CASE(bfs_on_undirected_graph_follows_edges_both_ways) {
    auto g = build(false, 5, false, {{0, 1, 1}, {1, 2, 1}, {3, 4, 1}});
    const ads::BfsResult r = ads::bfs(*g, 2);
    CHECK((r.order == Vertices{2, 1, 0}));
    CHECK_EQ(r.hops[0], 2);
    CHECK_EQ(r.hops[3], ads::no_vertex);  // other component
}

TEST_CASE(dijkstra_matches_bellman_ford_on_random_graphs) {
    std::mt19937 rng(10);
    for (int round = 0; round < 60; ++round) {
        const std::size_t n = 2 + rng() % 14;
        const bool directed = round % 2 == 0;
        const bool matrix = round % 3 == 0;
        auto g = make(matrix, n, directed);
        std::vector<Edge> edges;
        for (int i = 0; i < static_cast<int>(n * 3); ++i) {
            const Vertex u = rng() % n;
            const Vertex v = rng() % n;
            const Weight w = static_cast<Weight>(rng() % 30);
            if (g->add_edge(u, v, w)) {
                edges.push_back({u, v, w});
            } else {
                for (Edge& e : edges) {  // weight update of an existing edge
                    if ((e.from == u && e.to == v) || (!directed && e.from == v && e.to == u)) {
                        e.weight = w;
                    }
                }
            }
        }
        if (!directed) {  // list both orientations for the reference algorithm
            const std::size_t count = edges.size();
            for (std::size_t i = 0; i < count; ++i) {
                edges.push_back({edges[i].to, edges[i].from, edges[i].weight});
            }
        }
        std::vector<Weight> expected(n, ads::infinity);
        expected[0] = 0;
        for (std::size_t pass = 0; pass < n; ++pass) {
            for (const Edge& e : edges) {
                if (expected[e.from] != ads::infinity && expected[e.from] + e.weight < expected[e.to]) {
                    expected[e.to] = expected[e.from] + e.weight;
                }
            }
        }
        const ads::ShortestPaths r = ads::dijkstra(*g, 0);
        CHECK(r.distance == expected);
        // Every reconstructed path must be a real path whose weights add up.
        for (Vertex t = 0; t < n; ++t) {
            const Vertices path = ads::path_to(r, t);
            if (expected[t] == ads::infinity) {
                CHECK(path.empty());
                continue;
            }
            Weight total = 0;
            for (std::size_t i = 0; i + 1 < path.size(); ++i) {
                total += g->edge_weight(path[i], path[i + 1]).value();
            }
            CHECK_EQ(total, expected[t]);
        }
    }
}

TEST_CASE(topological_sort_is_valid_on_random_dags) {
    std::mt19937 rng(11);
    for (int round = 0; round < 40; ++round) {
        const std::size_t n = 1 + rng() % 30;
        auto g = make(round % 2 == 0, n, true);
        std::vector<Vertex> label(n);  // random relabelling hides the construction order
        for (Vertex v = 0; v < n; ++v) {
            label[v] = v;
        }
        std::shuffle(label.begin(), label.end(), rng);
        for (int i = 0; i < static_cast<int>(2 * n); ++i) {
            const Vertex a = rng() % n;
            const Vertex b = rng() % n;
            if (a < b) {
                g->add_edge(label[a], label[b]);
            }
        }
        const auto order = ads::topological_sort(*g);
        CHECK(order.has_value());
        if (order) {
            CHECK(is_valid_topological_order(*g, *order));
        }
    }
}
