// Small helpers shared by the command-line demos.
#pragma once

#include <exception>
#include <iostream>
#include <istream>
#include <stdexcept>
#include <string>

namespace cli {

/// Runs `body`, turning exceptions into "error: ..." on stderr and exit code 1.
template <typename F>
int guarded(F&& body) {
    std::ios_base::sync_with_stdio(false);
    try {
        body();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 1;
    }
}

/// Reads one value of type T or throws std::invalid_argument naming `what`.
template <typename T>
T read(std::istream& in, const char* what) {
    T value;
    if (!(in >> value)) {
        throw std::invalid_argument(std::string("expected ") + what);
    }
    return value;
}

/// True if the command line contains the exact flag (e.g. "--linked").
inline bool has_flag(int argc, char** argv, const std::string& flag) {
    for (int i = 1; i < argc; ++i) {
        if (flag == argv[i]) {
            return true;
        }
    }
    return false;
}

}  // namespace cli
