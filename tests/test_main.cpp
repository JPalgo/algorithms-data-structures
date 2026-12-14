// Test runner: runs every registered test case.
//
//   ads_tests            run everything
//   ads_tests <text>     run only test cases whose name contains <text>
//   ads_tests --list     print the test case names
#include <cstddef>
#include <cstring>
#include <exception>
#include <iostream>
#include <string>

#include "test_framework.hpp"

int main(int argc, char** argv) {
    auto& state = ads_test::state();
    const std::string filter = argc > 1 ? argv[1] : "";

    if (filter == "--list") {
        for (const auto& test : state.cases) {
            std::cout << test.name << '\n';
        }
        return 0;
    }

    std::size_t run = 0;
    std::size_t failed = 0;
    for (const auto& test : state.cases) {
        if (!filter.empty() && std::strstr(test.name, filter.c_str()) == nullptr) {
            continue;
        }
        ++run;
        const std::size_t failures_before = state.failed_checks;
        try {
            test.run();
        } catch (const std::exception& error) {
            ++state.failed_checks;
            std::cerr << "  unexpected exception: " << error.what() << '\n';
        } catch (...) {
            ++state.failed_checks;
            std::cerr << "  unexpected non-standard exception\n";
        }
        const bool ok = state.failed_checks == failures_before;
        std::cout << (ok ? "[ ok ] " : "[FAIL] ") << test.name << '\n';
        failed += ok ? 0 : 1;
    }

    std::cout << '\n'
              << run << " test cases, " << state.checks << " checks, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
