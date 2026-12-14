<div align="center">

<img src="docs/banner.svg" alt="Algorithms and Data Structures in C++20" width="100%">

# algorithms-data-structures

**Header-only C++20 containers, sorting and graph algorithms, written from scratch and covered by unit tests.**

[![CI](https://github.com/JPalgo/algorithms-data-structures/actions/workflows/ci.yml/badge.svg)](https://github.com/JPalgo/algorithms-data-structures/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-4FD8EB.svg)](LICENSE)
![C++20](https://img.shields.io/badge/C%2B%2B-20-E9A23B)
![Header-only](https://img.shields.io/badge/header--only-yes-4FD8EB)
![Dependencies](https://img.shields.io/badge/dependencies-none-E9A23B)

</div>

## Overview

This repository collects the data structures and algorithms from my *Algorithms and Data Structures I/II* courses at Jagiellonian University, rewritten as a small reusable library. The original solutions were `int`-only programs that read commands from stdin; here every structure is a namespaced class template (`ads::`) with value semantics, proper exception safety and its own tests, and the command-line programs live on as thin demos in `examples/`.

There are no external dependencies. The stacks, queues, list and hash chains are built from raw nodes and buffers rather than wrapping STL containers; `std::vector` is used only where plain contiguous storage is enough (the heap's array, the hash table's bucket array, the graph's adjacency storage) and for the sequences the algorithms return. The tests run on a small framework (`tests/test_framework.hpp`) written for this repo.

## Features

- **Stacks** - array-backed (geometric growth) and linked.
- **Queues** - circular buffer that grows by doubling, and linked.
- **Doubly linked list** - sentinel node, bidirectional iterators, indexed access from the nearer end.
- **Hash table** - separate chaining, power-of-two buckets, automatic rehashing.
- **Binary heap / priority queue** - sift-up/sift-down, O(n) heapify, in-place **heap sort**.
- **Radix sort** - LSD, decimal digits, queue buckets, works for signed and unsigned integers of any width (digits are taken from `value - min`).
- **Infix to postfix** (shunting-yard) with precedence, associativity and a postfix evaluator.
- **Graphs** - one abstract `Graph` interface, two implementations (adjacency matrix and adjacency lists), directed or undirected, weighted or not, in/out degree.
- **Graph algorithms** - BFS, DFS (iterative), topological sort (Kahn), Dijkstra with path reconstruction.
- **Command-line demos** for each part, driven by a random command generator for differential testing.

## Complexity at a glance

`n` = number of elements, `d` = number of decimal digits of `max - min` of the sorted values, `L` = expression length.

| Component | Header | Main operations | Time | Extra space |
|---|---|---|---|---|
| `ArrayStack<T>` | `array_stack.hpp` | `push` / `pop` / `top` | amortised O(1) / O(1) / O(1) | O(n) |
| `LinkedStack<T>` | `linked_stack.hpp` | `push` / `pop` / `top` | O(1) worst case | O(n), one node per element |
| `ArrayQueue<T>` | `array_queue.hpp` | `push` / `pop` / `front` | amortised O(1) / O(1) / O(1) | O(n), capacity is a power of two |
| `LinkedQueue<T>` | `linked_queue.hpp` | `push` / `pop` / `front` | O(1) worst case | O(n) |
| `DoublyLinkedList<T>` | `linked_list.hpp` | push/pop at either end | O(1) | O(n) |
| | | `at`, `insert_at`, `erase_at` | O(min(i, n - i)) | |
| | | `find`, `remove`, `replace_first` | O(n) | |
| `HashDict<K, V>` | `hash_dict.hpp` | `insert`, `find`, `erase` | amortised O(1) expected, O(n) worst case | O(n) |
| `BinaryHeap<T>` | `binary_heap.hpp` | `push` / `pop` / `top` | O(log n) / O(log n) / O(1) | O(n) |
| | | build from a range | O(n) | |
| `heap_sort` | `binary_heap.hpp` | sort a range in place | O(n log n) worst case, not stable | O(1) |
| `radix_sort` | `radix_sort.hpp` | sort a `vector` of integers | O(d * (n + 10)), stable passes | O(n) |
| `infix_to_postfix` | `expression.hpp` | convert / evaluate | O(L) | O(L) |

`V` = vertices, `E` = edges, `deg(v)` = degree of vertex `v`:

| Graph operation | Adjacency matrix | Adjacency lists |
|---|---|---|
| memory | O(V^2) | O(V + E) |
| `add_edge`, `has_edge`, `edge_weight` | O(1) | O(deg(u)) |
| `out_degree` | O(V) | O(1) |
| `out_arcs`, `out_neighbors` | O(V) | O(deg(v)) |
| `in_degree` | O(V) | O(1) |
| `in_neighbors` | O(V) | O(deg(v)) - directed lists keep a reverse list |
| `bfs`, `dfs`, `topological_sort` | O(V^2) | O(V + E) |
| `dijkstra` (binary heap) | O(V^2 + E log V) | O((V + E) log V) |

## Architecture

```mermaid
flowchart LR
    subgraph containers [Containers]
        AS[ArrayStack]
        LS[LinkedStack]
        AQ[ArrayQueue]
        LQ[LinkedQueue]
        DL[DoublyLinkedList]
        HD[HashDict]
        BH[BinaryHeap]
    end

    subgraph graphs [Graphs]
        G{{"Graph interface"}}
        AM[AdjacencyMatrixGraph]
        AL[AdjacencyListGraph]
        GA["bfs, dfs, topological_sort, dijkstra"]
    end

    G --> AM
    G --> AL
    GA --> G
    GA -->|frontier| AQ
    GA -->|explicit stack| LS
    GA -->|priority queue| BH

    RX["radix_sort"] -->|digit buckets| LQ
    EX["infix_to_postfix, evaluate_postfix"] --> LS
    EX --> AS
    HS["heap_sort"] -->|shared sift routines| BH

    CLI["examples: CLI demos"] --> containers
    CLI --> graphs
    T["tests: unit and smoke"] --> containers
    T --> graphs
```

The structures are reused by the algorithms instead of reaching for the standard library: BFS keeps its frontier in an `ArrayQueue`, DFS keeps its call frames in a `LinkedStack`, Dijkstra uses the `BinaryHeap`, and radix sort uses `LinkedQueue` buckets.

## Tech stack

C++20 (concepts, `std::construct_at`, `std::bit_ceil`), GNU Make, CMake, GitHub Actions. No third-party libraries; the hash finaliser is the public-domain MurmurHash3 `fmix64` (credited in `hash_dict.hpp`).

## Getting started

Requirements: a C++20 compiler and GNU Make, or CMake 3.20+. The library is header-only: add `include/` to your include path. I develop with GCC 15 (MinGW-w64 on Windows); CI uses the GCC that ships with `ubuntu-latest`. Clang and MSVC have not been tried.

```cpp
#include "ads/graph.hpp"
#include "ads/graph_algorithms.hpp"

ads::AdjacencyListGraph g(4, /*directed=*/true);
g.add_edge(0, 1, 5);
g.add_edge(1, 2, 1);
g.add_edge(0, 2, 9);

auto paths = ads::dijkstra(g, 0);          // distances + parents
auto route = ads::path_to(paths, 2);       // {0, 1, 2}, total weight 6
```

Build, test and run the demos with Make (on Windows with MinGW call `mingw32-make`):

```sh
make test        # build and run the unit tests
make smoke       # build the demos and check them against tests/smoke/*.expected
make examples    # binaries end up in build/bin
```

or with CMake:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

On Windows with MinGW add `-G "MinGW Makefiles"` to the first command. The CMake `smoke_tests` entry is registered on Unix-like systems only (it needs `sh`); on Windows run `make smoke` instead.

Try the demos (paths are relative to the repository root; on Windows the binaries have an `.exe` suffix):

```sh
echo '( 2 + ( 3 * 4 ) )' | build/bin/rpn_cli            # 2 3 4 * +
echo '2 + 3 * (4 - 1)'   | build/bin/rpn_cli --eval     # 11
echo '31 2 10 -5'        | build/bin/radix_cli           # sorted, one number per line
build/bin/command_generator stack 1000 42 | build/bin/stack_cli --linked
build/bin/graph_cli < examples/data/graph.txt            # degrees, BFS, DFS, topological sort, Dijkstra
echo house | build/bin/dict_cli examples/data/words.txt  # dom
```

## Testing

```sh
make test                      # all unit tests
build/bin/ads_tests heap       # only the test cases whose name contains "heap"
build/bin/ads_tests --list     # list the test cases
```

The suite has 82 test cases. Besides example-based tests it uses:

- **model-based randomised tests** - every container is driven with thousands to tens of thousands of random operations and compared against `std::vector`, `std::deque` or `std::unordered_map`;
- **differential tests** - the matrix and list graphs must agree under random edits; Dijkstra is checked against Bellman-Ford on random graphs; topological orders are validated edge by edge;
- **lifetime tests** - a `Tracked` element type counts live instances to catch leaks and double destruction, and a copy-only `Fragile` type throws in the middle of a reallocation to check exception safety;
- **smoke tests** (`tests/smoke.sh`) - run the demos on fixed inputs and compare outputs; array and linked variants must print identical results on randomly generated command streams.

CI (`.github/workflows/ci.yml`) builds with `-std=c++20 -Wall -Wextra -Wpedantic -Werror` on `ubuntu-latest`, runs the unit and smoke tests, and runs the unit tests again under AddressSanitizer and UndefinedBehaviorSanitizer (`-DADS_SANITIZE=ON`, or `make sanitize` on a machine with the sanitizer runtimes).

## Project structure

```
include/ads/
  array_stack.hpp  linked_stack.hpp        stacks
  array_queue.hpp  linked_queue.hpp        queues
  linked_list.hpp                          doubly linked list with sentinel
  hash_dict.hpp                            chained hash table
  binary_heap.hpp                          heap, priority queue, heap_sort
  radix_sort.hpp                           LSD radix sort
  expression.hpp                           infix -> postfix, postfix evaluation
  graph.hpp                                Graph interface + matrix/list implementations
  graph_algorithms.hpp                     BFS, DFS, topological sort, Dijkstra
  detail/relocate.hpp                      shared exception-safe element transfer
examples/                                  command-line demos and sample data
tests/                                     test framework, unit tests, smoke tests
CMakeLists.txt  Makefile                   CMake for CI, Make for quick local use
```

## Design decisions & trade-offs

- **Sentinel node in the list.** A circular doubly linked list closed by one value-less sentinel has no null links, so insertion and removal need no `if (head)` / `if (tail)` branches and `end()` is just the sentinel's address. The cost is that the sentinel lives inside the list object: moving or swapping a list must re-point the neighbours of the sentinel at the new address (`adopt()` in `linked_list.hpp`). Because the sentinel stores no `T`, element types need not be default-constructible.
- **Walking from the nearer end.** `at(i)`, `insert_at` and `erase_at` start at the front when `i < n / 2` and at the back otherwise, halving the worst-case walk to O(min(i, n - i)).
- **Circular buffer growth.** `ArrayQueue` keeps its capacity at a power of two, so wrapping is `(i + 1) & (capacity - 1)` instead of a modulo. When the buffer is full it allocates twice the space and copies the ring out in logical order (at most two contiguous runs), which resets the head to slot 0.
- **Build the new element first.** `push(s.top())` passes a reference into the buffer that is about to be replaced; the array containers construct the new element in the new buffer before relocating the old ones, so aliasing arguments are safe. The tests cover this.
- **`pop()` returns the value.** `std::stack::pop` returns `void` because returning by value can lose the element if copying throws. Here `pop()` moves the element out, which cannot lose it for nothrow-movable types and keeps the API short; `top()` is there for the peek-then-decide style.
- **Hash scrambling.** Bucket indices come from a bit mask, which is fast but only looks at the low bits of the hash. `std::hash<int>` is the identity on common implementations, so the hash is passed through a 64-bit finaliser first; nodes cache it, so rehashing only re-links nodes.
- **Iterative DFS, lazy Dijkstra.** DFS uses an explicit stack, so a 200 000-vertex path graph cannot overflow the call stack (it is a test). Dijkstra pushes duplicate heap entries and skips stale ones instead of implementing decrease-key, trading a few extra heap entries for a much simpler heap.
- **Matrix vs. lists behind one interface.** Both graphs implement the same virtual interface and are tested against each other. The virtual call per query is negligible next to the O(V) or O(deg) work behind it, and it lets every algorithm run on either representation.
- **Simple graphs only.** Adding an existing edge updates its weight instead of creating a parallel edge; this keeps both representations equivalent.

## What I'd improve next

- Benchmarks comparing the array and linked variants and the two graph representations (cache behaviour is the interesting part).
- Allocator support and `noexcept`/`constexpr` polish for the containers.
- Decrease-key (indexed heap) as an alternative to lazy deletion in Dijkstra.
- Labelled vertices for graphs (mapping names to indices with `HashDict`), plus Bellman-Ford and minimum spanning trees.
- Open addressing as a second hash-table strategy.
- Balanced search trees (AVL or red-black) next to the hash table.

## License

MIT - see [LICENSE](LICENSE). Copyright (c) 2026 Jakub Pawlikowski.
