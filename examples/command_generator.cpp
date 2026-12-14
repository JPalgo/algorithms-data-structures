// Random command streams for stack_cli, queue_cli and list_cli.
//
// Usage:  command_generator <stack|queue|list> <n> [seed]
//
// Prints n followed by n random commands. The same seed always produces the
// same stream, which makes failures reproducible; without a seed the stream
// differs on every run.
#include <cstdint>
#include <iostream>
#include <random>
#include <string>

#include "cli_common.hpp"

int main(int argc, char** argv) {
    return cli::guarded([&] {
        if (argc < 3 || argc > 4) {
            throw std::invalid_argument("usage: command_generator <stack|queue|list> <n> [seed]");
        }
        const std::string kind = argv[1];
        const std::string count_text = argv[2];
        if (count_text.empty() || count_text.find_first_not_of("0123456789") != std::string::npos ||
            count_text.size() > 9) {
            throw std::invalid_argument("n must be a non-negative integer below 10^9");
        }
        const long long n = std::stoll(count_text);
        std::mt19937 rng(argc == 4 ? static_cast<std::uint32_t>(std::stoul(argv[3])) : std::random_device{}());
        std::uniform_int_distribution<int> value(0, 1000);

        std::cout << n << '\n';
        for (long long i = 0; i < n; ++i) {
            if (kind == "stack" || kind == "queue") {
                switch (rng() % 3) {
                    case 0: std::cout << "A " << value(rng) << '\n'; break;
                    case 1: std::cout << "D\n"; break;
                    default: std::cout << "S\n"; break;
                }
            } else if (kind == "list") {
                switch (rng() % 6) {
                    case 0: std::cout << "F " << value(rng) << '\n'; break;
                    case 1: std::cout << "B " << value(rng) << '\n'; break;
                    case 2: std::cout << "f\n"; break;
                    case 3: std::cout << "b\n"; break;
                    case 4: std::cout << "R " << value(rng) << ' ' << value(rng) << '\n'; break;
                    default: std::cout << "S\n"; break;
                }
            } else {
                throw std::invalid_argument("kind must be stack, queue or list");
            }
        }
    });
}
