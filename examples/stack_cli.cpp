// Stack driven by a stream of commands.
//
// Input:  n, then n commands: "A x" push x, "D" pop (prints the value or EMPTY),
//         "S" print the size.
// Usage:  stack_cli [--linked] < commands.txt      (array-backed unless --linked)
//         command_generator stack 1000 | stack_cli
#include <iostream>
#include <string>

#include "ads/array_stack.hpp"
#include "ads/linked_stack.hpp"
#include "cli_common.hpp"

namespace {

template <typename Stack>
void run(std::istream& in, std::ostream& out) {
    const auto n = cli::read<long long>(in, "number of commands");
    if (n < 0) {
        throw std::invalid_argument("number of commands must not be negative");
    }
    Stack stack;
    for (long long i = 0; i < n; ++i) {
        const auto op = cli::read<std::string>(in, "a command");
        if (op == "A") {
            stack.push(cli::read<int>(in, "an integer after A"));
        } else if (op == "D") {
            if (stack.empty()) {
                out << "EMPTY\n";
            } else {
                out << stack.pop() << '\n';
            }
        } else if (op == "S") {
            out << stack.size() << '\n';
        } else {
            throw std::invalid_argument("unknown command '" + op + "'");
        }
    }
}

}  // namespace

int main(int argc, char** argv) {
    return cli::guarded([&] {
        if (cli::has_flag(argc, argv, "--linked")) {
            run<ads::LinkedStack<int>>(std::cin, std::cout);
        } else {
            run<ads::ArrayStack<int>>(std::cin, std::cout);
        }
    });
}
