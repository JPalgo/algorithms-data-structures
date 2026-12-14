// Doubly linked list driven by a stream of commands.
//
// Input:  n, then n commands:
//           F x    push x at the front          B x    push x at the back
//           f      pop the front (value/EMPTY)  b      pop the back (value/EMPTY)
//           R x y  replace the first x by y     (prints TRUE or FALSE)
//           S      print the size
// Usage:  list_cli < commands.txt
//         command_generator list 1000 | list_cli
#include <iostream>
#include <string>

#include "ads/linked_list.hpp"
#include "cli_common.hpp"

int main() {
    return cli::guarded([] {
        auto& in = std::cin;
        auto& out = std::cout;
        const auto n = cli::read<long long>(in, "number of commands");
        if (n < 0) {
            throw std::invalid_argument("number of commands must not be negative");
        }
        ads::DoublyLinkedList<int> list;
        for (long long i = 0; i < n; ++i) {
            const auto op = cli::read<std::string>(in, "a command");
            if (op == "F") {
                list.push_front(cli::read<int>(in, "an integer after F"));
            } else if (op == "B") {
                list.push_back(cli::read<int>(in, "an integer after B"));
            } else if (op == "f" || op == "b") {
                if (list.empty()) {
                    out << "EMPTY\n";
                } else {
                    out << (op == "f" ? list.pop_front() : list.pop_back()) << '\n';
                }
            } else if (op == "R") {
                const int from = cli::read<int>(in, "two integers after R");
                const int to = cli::read<int>(in, "two integers after R");
                out << (list.replace_first(from, to) ? "TRUE" : "FALSE") << '\n';
            } else if (op == "S") {
                out << list.size() << '\n';
            } else {
                throw std::invalid_argument("unknown command '" + op + "'");
            }
        }
    });
}
