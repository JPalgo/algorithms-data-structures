// Graph interface with adjacency-matrix and adjacency-list implementations.
#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

namespace ads {

using Vertex = std::size_t;
using Weight = std::int64_t;

/// Marks "no vertex" (no parent, unreachable) in the results of graph algorithms.
inline constexpr Vertex no_vertex = std::numeric_limits<Vertex>::max();
/// Distance of an unreachable vertex.
inline constexpr Weight infinity = std::numeric_limits<Weight>::max();

/// Outgoing edge as seen from its tail: target vertex and weight.
struct Arc {
    Vertex to;
    Weight weight;

    friend bool operator==(const Arc&, const Arc&) = default;
};

/// Abstract simple graph on the vertices 0 .. vertex_count() - 1.
///
/// "Simple" means there is at most one edge per ordered pair (per unordered
/// pair when undirected): adding an existing edge only updates its weight.
/// Self-loops are allowed. Unweighted graphs just use the default weight 1.
///
/// Both implementations answer the same questions with different costs, see
/// the table in the README. Calls with an invalid vertex throw std::out_of_range.
class Graph {
public:
    virtual ~Graph() = default;

    std::size_t vertex_count() const noexcept { return vertex_count_; }
    /// Number of edges; an undirected edge is counted once.
    std::size_t edge_count() const noexcept { return edge_count_; }
    bool directed() const noexcept { return directed_; }

    /// Adds the edge u -> v (or u - v if undirected). Returns true if the edge
    /// is new, false if it already existed and only its weight was updated.
    virtual bool add_edge(Vertex u, Vertex v, Weight weight = 1) = 0;
    /// Removes the edge; returns whether it existed.
    virtual bool remove_edge(Vertex u, Vertex v) = 0;
    virtual bool has_edge(Vertex u, Vertex v) const = 0;
    virtual std::optional<Weight> edge_weight(Vertex u, Vertex v) const = 0;

    /// Edges leaving `v` (all incident edges if undirected).
    virtual std::vector<Arc> out_arcs(Vertex v) const = 0;
    /// Vertices with an edge into `v` (all neighbours if undirected).
    virtual std::vector<Vertex> in_neighbors(Vertex v) const = 0;

    virtual std::size_t out_degree(Vertex v) const = 0;
    virtual std::size_t in_degree(Vertex v) const = 0;

    std::vector<Vertex> out_neighbors(Vertex v) const {
        std::vector<Vertex> result;
        for (const Arc& arc : out_arcs(v)) {
            result.push_back(arc.to);
        }
        return result;
    }

    /// Number of edge endpoints at `v`. Undirected: the usual degree (a
    /// self-loop counts twice). Directed: in-degree plus out-degree.
    std::size_t degree(Vertex v) const {
        if (directed_) {
            return in_degree(v) + out_degree(v);
        }
        return out_degree(v) + (has_edge(v, v) ? 1 : 0);
    }

protected:
    Graph(std::size_t vertex_count, bool directed) : vertex_count_(vertex_count), directed_(directed) {}

    void check_vertex(Vertex v) const {
        if (v >= vertex_count_) {
            throw std::out_of_range("Graph: vertex out of range");
        }
    }

    std::size_t edge_count_ = 0;

private:
    std::size_t vertex_count_;
    bool directed_;
};

/// Adjacency matrix: a dense V x V table of optional weights.
class AdjacencyMatrixGraph final : public Graph {
public:
    AdjacencyMatrixGraph(std::size_t vertex_count, bool directed)
        : Graph(vertex_count, directed), cells_(vertex_count * vertex_count) {}

    bool add_edge(Vertex u, Vertex v, Weight weight = 1) override {
        check_vertex(u);
        check_vertex(v);
        const bool is_new = !cells_[index(u, v)].has_value();
        cells_[index(u, v)] = weight;
        if (!directed()) {
            cells_[index(v, u)] = weight;
        }
        if (is_new) {
            ++edge_count_;
        }
        return is_new;
    }

    bool remove_edge(Vertex u, Vertex v) override {
        check_vertex(u);
        check_vertex(v);
        if (!cells_[index(u, v)].has_value()) {
            return false;
        }
        cells_[index(u, v)].reset();
        if (!directed()) {
            cells_[index(v, u)].reset();
        }
        --edge_count_;
        return true;
    }

    bool has_edge(Vertex u, Vertex v) const override {
        check_vertex(u);
        check_vertex(v);
        return cells_[index(u, v)].has_value();
    }

    std::optional<Weight> edge_weight(Vertex u, Vertex v) const override {
        check_vertex(u);
        check_vertex(v);
        return cells_[index(u, v)];
    }

    // Neighbours come out in ascending vertex order.
    std::vector<Arc> out_arcs(Vertex v) const override {
        check_vertex(v);
        std::vector<Arc> result;
        for (Vertex to = 0; to < vertex_count(); ++to) {
            if (const auto& cell = cells_[index(v, to)]) {
                result.push_back({to, *cell});
            }
        }
        return result;
    }

    std::vector<Vertex> in_neighbors(Vertex v) const override {
        check_vertex(v);
        std::vector<Vertex> result;
        for (Vertex from = 0; from < vertex_count(); ++from) {
            if (cells_[index(from, v)]) {
                result.push_back(from);
            }
        }
        return result;
    }

    std::size_t out_degree(Vertex v) const override {
        check_vertex(v);
        std::size_t count = 0;
        for (Vertex to = 0; to < vertex_count(); ++to) {
            count += cells_[index(v, to)].has_value() ? 1 : 0;
        }
        return count;
    }

    std::size_t in_degree(Vertex v) const override {
        check_vertex(v);
        std::size_t count = 0;
        for (Vertex from = 0; from < vertex_count(); ++from) {
            count += cells_[index(from, v)].has_value() ? 1 : 0;
        }
        return count;
    }

private:
    std::size_t index(Vertex row, Vertex column) const noexcept { return row * vertex_count() + column; }

    std::vector<std::optional<Weight>> cells_;
};

/// Adjacency lists: one vector of outgoing arcs per vertex. Directed graphs
/// additionally keep the reverse lists so that in-degree and incoming
/// neighbours do not need a scan of the whole graph.
class AdjacencyListGraph final : public Graph {
public:
    AdjacencyListGraph(std::size_t vertex_count, bool directed)
        : Graph(vertex_count, directed), out_(vertex_count), in_(directed ? vertex_count : 0) {}

    bool add_edge(Vertex u, Vertex v, Weight weight = 1) override {
        check_vertex(u);
        check_vertex(v);
        if (Arc* existing = find_arc(u, v)) {
            existing->weight = weight;
            if (!directed() && u != v) {
                find_arc(v, u)->weight = weight;
            }
            return false;
        }
        out_[u].push_back({v, weight});
        if (directed()) {
            in_[v].push_back(u);
        } else if (u != v) {
            out_[v].push_back({u, weight});
        }
        ++edge_count_;
        return true;
    }

    bool remove_edge(Vertex u, Vertex v) override {
        check_vertex(u);
        check_vertex(v);
        if (find_arc(u, v) == nullptr) {
            return false;
        }
        erase_arc(u, v);
        if (directed()) {
            auto& sources = in_[v];
            for (auto it = sources.begin(); it != sources.end(); ++it) {
                if (*it == u) {
                    sources.erase(it);
                    break;
                }
            }
        } else if (u != v) {
            erase_arc(v, u);
        }
        --edge_count_;
        return true;
    }

    bool has_edge(Vertex u, Vertex v) const override {
        check_vertex(u);
        check_vertex(v);
        return find_arc(u, v) != nullptr;
    }

    std::optional<Weight> edge_weight(Vertex u, Vertex v) const override {
        check_vertex(u);
        check_vertex(v);
        if (const Arc* arc = find_arc(u, v)) {
            return arc->weight;
        }
        return std::nullopt;
    }

    // Neighbours come out in insertion order.
    std::vector<Arc> out_arcs(Vertex v) const override {
        check_vertex(v);
        return out_[v];
    }

    std::vector<Vertex> in_neighbors(Vertex v) const override {
        check_vertex(v);
        return directed() ? in_[v] : out_neighbors(v);
    }

    std::size_t out_degree(Vertex v) const override {
        check_vertex(v);
        return out_[v].size();
    }

    std::size_t in_degree(Vertex v) const override {
        check_vertex(v);
        return directed() ? in_[v].size() : out_[v].size();
    }

private:
    Arc* find_arc(Vertex u, Vertex v) {
        for (Arc& arc : out_[u]) {
            if (arc.to == v) {
                return &arc;
            }
        }
        return nullptr;
    }

    const Arc* find_arc(Vertex u, Vertex v) const {
        for (const Arc& arc : out_[u]) {
            if (arc.to == v) {
                return &arc;
            }
        }
        return nullptr;
    }

    void erase_arc(Vertex u, Vertex v) {
        auto& arcs = out_[u];
        for (auto it = arcs.begin(); it != arcs.end(); ++it) {
            if (it->to == v) {
                arcs.erase(it);
                return;
            }
        }
    }

    std::vector<std::vector<Arc>> out_;
    std::vector<std::vector<Vertex>> in_;
};

}  // namespace ads
