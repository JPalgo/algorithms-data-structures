// Traversals, topological sort and shortest paths on ads::Graph.
#pragma once

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "array_queue.hpp"
#include "binary_heap.hpp"
#include "graph.hpp"
#include "linked_stack.hpp"

namespace ads {

struct BfsResult {
    std::vector<Vertex> order;     ///< vertices in the order they were discovered
    std::vector<std::size_t> hops; ///< edge count from the source; no_vertex if unreachable
    std::vector<Vertex> parent;    ///< BFS-tree parent; no_vertex for the source and unreachable vertices
};

/// Breadth-first search from `source`: O(V + E) with adjacency lists,
/// O(V^2) with an adjacency matrix. Finds fewest-edge paths.
inline BfsResult bfs(const Graph& graph, Vertex source) {
    if (source >= graph.vertex_count()) {
        throw std::out_of_range("bfs: source vertex out of range");
    }
    BfsResult result;
    result.hops.assign(graph.vertex_count(), no_vertex);
    result.parent.assign(graph.vertex_count(), no_vertex);

    ArrayQueue<Vertex> frontier;
    result.hops[source] = 0;
    frontier.push(source);
    while (!frontier.empty()) {
        const Vertex u = frontier.pop();
        result.order.push_back(u);
        for (const Vertex v : graph.out_neighbors(u)) {
            if (result.hops[v] == no_vertex) {
                result.hops[v] = result.hops[u] + 1;
                result.parent[v] = u;
                frontier.push(v);
            }
        }
    }
    return result;
}

struct DfsResult {
    std::vector<Vertex> preorder;   ///< vertices in discovery order
    std::vector<Vertex> postorder;  ///< vertices in finishing order
    std::vector<Vertex> parent;     ///< DFS-forest parent; no_vertex for roots and unvisited vertices
};

namespace detail {

// Iterative depth-first search: an explicit stack of (vertex, remaining
// neighbours) frames replaces recursion, so deep graphs cannot overflow the
// call stack.
inline void dfs_from(const Graph& graph, Vertex root, std::vector<bool>& visited, DfsResult& result) {
    struct Frame {
        Vertex vertex;
        std::vector<Vertex> neighbors;
        std::size_t next;
    };

    LinkedStack<Frame> stack;
    visited[root] = true;
    result.preorder.push_back(root);
    stack.push({root, graph.out_neighbors(root), 0});
    while (!stack.empty()) {
        Frame& frame = stack.top();
        if (frame.next == frame.neighbors.size()) {
            result.postorder.push_back(frame.vertex);
            stack.pop();
            continue;
        }
        const Vertex parent = frame.vertex;
        const Vertex v = frame.neighbors[frame.next++];
        if (!visited[v]) {
            visited[v] = true;
            result.parent[v] = parent;
            result.preorder.push_back(v);
            stack.push({v, graph.out_neighbors(v), 0});  // `frame` stays valid (nodes are heap-allocated) but is no longer the top
        }
    }
}

}  // namespace detail

/// Depth-first search restricted to the vertices reachable from `source`.
inline DfsResult dfs(const Graph& graph, Vertex source) {
    if (source >= graph.vertex_count()) {
        throw std::out_of_range("dfs: source vertex out of range");
    }
    DfsResult result;
    result.parent.assign(graph.vertex_count(), no_vertex);
    std::vector<bool> visited(graph.vertex_count(), false);
    detail::dfs_from(graph, source, visited, result);
    return result;
}

/// Depth-first search over the whole graph; new trees start at the smallest
/// unvisited vertex.
inline DfsResult dfs_forest(const Graph& graph) {
    DfsResult result;
    result.parent.assign(graph.vertex_count(), no_vertex);
    std::vector<bool> visited(graph.vertex_count(), false);
    for (Vertex root = 0; root < graph.vertex_count(); ++root) {
        if (!visited[root]) {
            detail::dfs_from(graph, root, visited, result);
        }
    }
    return result;
}

/// Kahn's algorithm. Returns the vertices in an order where every edge points
/// forward, or std::nullopt if the graph has a cycle. Directed graphs only.
inline std::optional<std::vector<Vertex>> topological_sort(const Graph& graph) {
    if (!graph.directed()) {
        throw std::invalid_argument("topological_sort: graph must be directed");
    }
    const std::size_t n = graph.vertex_count();
    std::vector<std::size_t> pending(n);
    ArrayQueue<Vertex> ready;
    for (Vertex v = 0; v < n; ++v) {
        pending[v] = graph.in_degree(v);
        if (pending[v] == 0) {
            ready.push(v);
        }
    }
    std::vector<Vertex> order;
    order.reserve(n);
    while (!ready.empty()) {
        const Vertex u = ready.pop();
        order.push_back(u);
        for (const Vertex v : graph.out_neighbors(u)) {
            if (--pending[v] == 0) {
                ready.push(v);
            }
        }
    }
    if (order.size() != n) {
        return std::nullopt;
    }
    return order;
}

struct ShortestPaths {
    Vertex source = 0;
    std::vector<Weight> distance;  ///< infinity if unreachable
    std::vector<Vertex> parent;    ///< predecessor on a shortest path; no_vertex if none
};

/// Dijkstra's algorithm with a binary-heap priority queue and lazy deletion
/// (stale queue entries are skipped instead of decreasing keys):
/// O((V + E) log V) with adjacency lists. Throws std::invalid_argument if it meets a
/// negative edge weight (so only weights reachable from `source` are checked) and
/// std::overflow_error if a path length would reach `infinity` (INT64_MAX), which
/// doubles as the "unreachable" marker.
inline ShortestPaths dijkstra(const Graph& graph, Vertex source) {
    if (source >= graph.vertex_count()) {
        throw std::out_of_range("dijkstra: source vertex out of range");
    }
    ShortestPaths result;
    result.source = source;
    result.distance.assign(graph.vertex_count(), infinity);
    result.parent.assign(graph.vertex_count(), no_vertex);

    using Entry = std::pair<Weight, Vertex>;  // (distance, vertex); smallest distance first
    BinaryHeap<Entry> queue;
    result.distance[source] = 0;
    queue.push({0, source});
    while (!queue.empty()) {
        const auto [dist, u] = queue.pop();
        if (dist > result.distance[u]) {
            continue;  // outdated entry
        }
        for (const Arc& arc : graph.out_arcs(u)) {
            if (arc.weight < 0) {
                throw std::invalid_argument("dijkstra: negative edge weight");
            }
            if (arc.weight >= infinity - dist) {  // dist + weight would overflow or hit the marker
                throw std::overflow_error("dijkstra: path length exceeds the representable range");
            }
            const Weight candidate = dist + arc.weight;
            if (candidate < result.distance[arc.to]) {
                result.distance[arc.to] = candidate;
                result.parent[arc.to] = u;
                queue.push({candidate, arc.to});
            }
        }
    }
    return result;
}

/// Vertices of a shortest path from the source to `target` (both included), or
/// an empty vector if `target` is unreachable.
inline std::vector<Vertex> path_to(const ShortestPaths& paths, Vertex target) {
    if (target >= paths.distance.size()) {
        throw std::out_of_range("path_to: target vertex out of range");
    }
    std::vector<Vertex> path;
    if (paths.distance[target] == infinity) {
        return path;
    }
    for (Vertex v = target; v != no_vertex; v = paths.parent[v]) {
        path.push_back(v);
    }
    // Built from the target back to the source.
    for (std::size_t i = 0, j = path.size() - 1; i < j; ++i, --j) {
        std::swap(path[i], path[j]);
    }
    return path;
}

}  // namespace ads
