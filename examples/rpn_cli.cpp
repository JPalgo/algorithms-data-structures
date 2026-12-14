// Infix -> postfix converter.
//
// Reads one infix expression per line and prints it in reverse Polish
// notation; with --eval it prints the value of the expression instead.
// A malformed line produces "error: ..." on stderr and the program carries on.
//
// Usage:  echo '( 2 + ( 3 * 4 ) )' | rpn_cli        -> 2 3 4 * +
//         echo '2 + 3 * 4'         | rpn_cli --eval  -> 14
#include <iostream>
#include <string>

#include "ads/expression.hpp"
#include "cli_common.hpp"

int main(int argc, char** argv) {
    const bool evaluate = cli::has_flag(argc, argv, "--eval");
    int status = 0;
    std::string line;
    while (std::getline(std::cin, line)) {
        if (line.find_first_not_of(" \t\r") == std::string::npos) {
            continue;  // skip blank lines
        }
        try {
            const std::string postfix = ads::infix_to_postfix(line);
            if (evaluate) {
                std::cout << ads::evaluate_postfix(postfix) << '\n';
            } else {
                std::cout << postfix << '\n';
            }
        } catch (const std::exception& error) {
            std::cerr << "error: " << error.what() << '\n';
            status = 1;
        }
    }
    return status;
}
