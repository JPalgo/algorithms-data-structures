// Graph playground: build a graph, then run queries and algorithms on it.
//
// Input:
//   <directed|undirected> <matrix|list> <vertex count> <edge count>
//   <u> <v> [weight]          one line per edge, vertices are numbered from 0
//   <query>                   one per line until end of input
//
// Queries:
//   degree v         in/out degree (directed) or degree (undirected)
//   neighbors v      outgoing neighbours, and incoming ones for directed graphs
//   bfs s            breadth-first order from s with hop counts
//   dfs s            depth-first pre- and post-order from s
//   topo             a topological order, or a note that the graph has a cycle
//   dijkstra s       shortest distances from s, one "dist s->v" line per vertex
//   path s t         a shortest path from s to t
//
// Usage:  graph_cli < examples/data/graph.txt
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "ads/graph.hpp"
#include "ads/graph_algorithms.hpp"
#include "cli_common.hpp"

namespace {

void print_list(std::ostream& out, const std::vector<ads::Vertex>& vertices) {
    for (std::size_t i = 0; i < vertices.size(); ++i) {
        out << (i == 0 ? "" : " ") << vertices[i];
    }
    out << '\n';
}

void run_query(const ads::Graph& graph, const std::string& line, std::ostream& out) {
    std::istringstream words(line);
    const auto command = cli::read<std::string>(words, "a query");

    if (command == "degree") {
        const auto v = cli::read<ads::Vertex>(words, "a vertex");
        if (graph.directed()) {
            out << "in=" << graph.in_degree(v) << " out=" << graph.out_degree(v) << '\n';
        } else {
            out << "degree=" << graph.degree(v) << '\n';
        }
    } else if (command == "neighbors") {
        const auto v = cli::read<ads::Vertex>(words, "a vertex");
        out << (graph.directed() ? "out: " : "neighbors: ");
        print_list(out, graph.out_neighbors(v));
        if (graph.directed()) {
            out << "in: ";
            print_list(out, graph.in_neighbors(v));
        }
    } else if (command == "bfs") {
        const auto result = ads::bfs(graph, cli::read<ads::Vertex>(words, "a source vertex"));
        for (const ads::Vertex v : result.order) {
            out << v << " (hops " << result.hops[v] << ")\n";
        }
    } else if (command == "dfs") {
        const auto result = ads::dfs(graph, cli::read<ads::Vertex>(words, "a source vertex"));
        out << "preorder: ";
        print_list(out, result.preorder);
        out << "postorder: ";
        print_list(out, result.postorder);
    } else if (command == "topo") {
        const auto order = ads::topological_sort(graph);
        if (order) {
            out << "topological order: ";
            print_list(out, *order);
        } else {
            out << "no topological order: the graph has a cycle\n";
        }
    } else if (command == "dijkstra") {
        const auto source = cli::read<ads::Vertex>(words, "a source vertex");
        const auto paths = ads::dijkstra(graph, source);
        for (ads::Vertex v = 0; v < graph.vertex_count(); ++v) {
            out << "dist " << source << "->" << v << ": ";
            if (paths.distance[v] == ads::infinity) {
                out << "unreachable\n";
            } else {
                out << paths.distance[v] << '\n';
            }
        }
    } else if (command == "path") {
        const auto source = cli::read<ads::Vertex>(words, "a source vertex");
        const auto target = cli::read<ads::Vertex>(words, "a target vertex");
        const auto path = ads::path_to(ads::dijkstra(graph, source), target);
        out << "path " << source << "->" << target << ": ";
        if (path.empty()) {
            out << "unreachable\n";
        } else {
            print_list(out, path);
        }
    } else {
        throw std::invalid_argument("unknown query '" + command + "'");
    }
}

}  // namespace

int main() {
    return cli::guarded([] {
        const auto kind = cli::read<std::string>(std::cin, "'directed' or 'undirected'");
        const auto representation = cli::read<std::string>(std::cin, "'matrix' or 'list'");
        const auto n = cli::read<std::size_t>(std::cin, "the vertex count");
        const auto m = cli::read<std::size_t>(std::cin, "the edge count");
        if (kind != "directed" && kind != "undirected") {
            throw std::invalid_argument("graph kind must be 'directed' or 'undirected'");
        }
        const bool directed = kind == "directed";

        std::unique_ptr<ads::Graph> graph;
        if (representation == "matrix") {
            graph = std::make_unique<ads::AdjacencyMatrixGraph>(n, directed);
        } else if (representation == "list") {
            graph = std::make_unique<ads::AdjacencyListGraph>(n, directed);
        } else {
            throw std::invalid_argument("representation must be 'matrix' or 'list'");
        }

        std::string line;
        std::getline(std::cin, line);  // rest of the header line
        for (std::size_t i = 0; i < m; ++i) {
            if (!std::getline(std::cin, line)) {
                throw std::invalid_argument("fewer edge lines than announced");
            }
            std::istringstream edge(line);
            const auto u = cli::read<ads::Vertex>(edge, "edge start");
            const auto v = cli::read<ads::Vertex>(edge, "edge end");
            ads::Weight weight = 1;
            edge >> weight;  // optional third column
            if (edge.fail() && !edge.eof()) {
                throw std::invalid_argument("bad edge weight");
            }
            graph->add_edge(u, v, weight);
        }

        while (std::getline(std::cin, line)) {
            if (line.find_first_not_of(" \t\r") != std::string::npos) {
                run_query(*graph, line, std::cout);
            }
        }
    });
}
