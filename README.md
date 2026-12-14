# algorithms-data-structures

Data structures and algorithms from the Algorithms and Data Structures I/II (AISD) courses at Jagiellonian University. The original
assignments were `int`-only programs reading commands from stdin. I later rewrote them as header-only C++20 class templates in
namespace `ads::`, added tests, and kept the old command-line programs as small demos in `examples/`.

[![CI](https://github.com/JPalgo/algorithms-data-structures/actions/workflows/ci.yml/badge.svg)](https://github.com/JPalgo/algorithms-data-structures/actions/workflows/ci.yml)

## What's in it

- stacks: array-backed and linked (`array_stack.hpp`, `linked_stack.hpp`)
- queues: circular buffer that doubles when full, and linked (`array_queue.hpp`, `linked_queue.hpp`)
- doubly linked list with a sentinel node (`linked_list.hpp`)
- hash table with separate chaining and rehashing (`hash_dict.hpp`)
- binary heap / priority queue and in-place heap sort (`binary_heap.hpp`)
- LSD radix sort for signed and unsigned integers (`radix_sort.hpp`)
- infix to postfix (shunting-yard) and postfix evaluation (`expression.hpp`)
- graphs: adjacency matrix and adjacency lists behind one `Graph` interface, plus BFS, DFS, topological sort (Kahn) and Dijkstra (`graph.hpp`, `graph_algorithms.hpp`)

The containers are built from raw nodes and buffers, not on top of STL containers. `std::vector` is only used for plain storage
(heap array, bucket array, adjacency storage) and for returned results. No external dependencies.

## Build and test

Needs a C++20 compiler and GNU Make, or CMake 3.20+. I use GCC 15 (MinGW-w64) on Windows; on Windows run `mingw32-make`.

```sh
make test        # unit tests
make smoke       # build the demos and compare their output with tests/smoke/*.expected
make examples    # demo binaries go to build/bin
```

With CMake (add `-G "MinGW Makefiles"` on Windows; the smoke test is only registered on Unix-like systems):

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

CI builds on ubuntu-latest with `-Wall -Wextra -Wpedantic -Werror`, runs the unit and smoke tests, and runs the tests again
with AddressSanitizer + UBSan (`-DADS_SANITIZE=ON`, or `make sanitize` locally).

There are 82 test cases on a small test framework in `tests/test_framework.hpp`. Most containers are also tested with random
operations against `std::vector` / `std::deque` / `std::unordered_map`, Dijkstra is compared with Bellman-Ford on random graphs,
and a `Tracked` element type counts live objects to catch leaks.

Some demo runs:

```sh
echo '2 + 3 * (4 - 1)' | build/bin/rpn_cli --eval     # 11
echo '31 2 10 -5' | build/bin/radix_cli
build/bin/graph_cli < examples/data/graph.txt
build/bin/command_generator stack 1000 42 | build/bin/stack_cli --linked
```

## Complexity

| Structure | Operation | Time |
|---|---|---|
| ArrayStack / ArrayQueue | push, pop | amortised O(1) |
| LinkedStack / LinkedQueue | push, pop | O(1) |
| DoublyLinkedList | push/pop at either end | O(1) |
| DoublyLinkedList | `at(i)`, `insert_at`, `erase_at` | O(min(i, n - i)) |
| HashDict | insert, find, erase | O(1) expected, O(n) worst |
| BinaryHeap | push, pop | O(log n) |
| heap_sort | | O(n log n), not stable |
| radix_sort | | O(d * (n + 10)), d = digits of max - min |
| BFS / DFS / toposort | matrix vs lists | O(V^2) vs O(V + E) |
| Dijkstra | matrix vs lists | O(V^2 + E log V) vs O((V + E) log V) |

## Notes

- The list walks from whichever end is closer to `i`. Because the sentinel lives inside the list object, moving a list has to
  re-point its neighbours (`adopt()` in `linked_list.hpp`).
- `pop()` returns the value (moved out), unlike `std::stack::pop`.
- `std::hash<int>` is usually the identity and bucket index is a bit mask, so hashes go through MurmurHash3's `fmix64` first.
- DFS is iterative, so a 200 000-vertex path graph doesn't blow the call stack (there is a test for it). Dijkstra uses lazy
  deletion instead of decrease-key.
- Graphs are simple: adding an existing edge just updates its weight.
- Only tested with GCC, not Clang or MSVC.

TODO: benchmarks (array vs linked, matrix vs lists), indexed heap for Dijkstra, MST and Bellman-Ford, a balanced BST.

MIT license.
