// Sorts whitespace-separated integers with radix sort (or heap sort).
//
// Usage:  printf '31 2 10\n' | radix_cli            -> 2 10 31, one per line
//         printf '31 2 10\n' | radix_cli --heap     -> same result via heap sort
#include <iostream>
#include <vector>

#include "ads/binary_heap.hpp"
#include "ads/radix_sort.hpp"
#include "cli_common.hpp"

int main(int argc, char** argv) {
    return cli::guarded([&] {
        std::vector<long long> values;
        long long x;
        while (std::cin >> x) {
            values.push_back(x);
        }
        if (!std::cin.eof()) {
            throw std::invalid_argument("input contains something that is not an integer");
        }
        if (cli::has_flag(argc, argv, "--heap")) {
            ads::heap_sort(values.begin(), values.end());
        } else {
            ads::radix_sort(values);
        }
        for (const long long value : values) {
            std::cout << value << '\n';
        }
    });
}
