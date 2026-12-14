// Queue driven by a stream of commands.
//
// Input:  n, then n commands: "A x" enqueue x, "D" dequeue (prints the value or
//         EMPTY), "S" print the size.
// Usage:  queue_cli [--linked] < commands.txt   (circular buffer unless --linked)
//         command_generator queue 1000 | queue_cli
#include <iostream>
#include <string>

#include "ads/array_queue.hpp"
#include "ads/linked_queue.hpp"
#include "cli_common.hpp"

namespace {

template <typename Queue>
void run(std::istream& in, std::ostream& out) {
    const auto n = cli::read<long long>(in, "number of commands");
    if (n < 0) {
        throw std::invalid_argument("number of commands must not be negative");
    }
    Queue queue;
    for (long long i = 0; i < n; ++i) {
        const auto op = cli::read<std::string>(in, "a command");
        if (op == "A") {
            queue.push(cli::read<int>(in, "an integer after A"));
        } else if (op == "D") {
            if (queue.empty()) {
                out << "EMPTY\n";
            } else {
                out << queue.pop() << '\n';
            }
        } else if (op == "S") {
            out << queue.size() << '\n';
        } else {
            throw std::invalid_argument("unknown command '" + op + "'");
        }
    }
}

}  // namespace

int main(int argc, char** argv) {
    return cli::guarded([&] {
        if (cli::has_flag(argc, argv, "--linked")) {
            run<ads::LinkedQueue<int>>(std::cin, std::cout);
        } else {
            run<ads::ArrayQueue<int>>(std::cin, std::cout);
        }
    });
}
