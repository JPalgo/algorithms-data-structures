// Dictionary lookup with a hash table.
//
// Loads "key value" pairs (whitespace separated) from the given file, then
// reads keys from stdin and prints the matching value, or "-" if there is none.
//
// Usage:  dict_cli examples/data/words.txt < queries.txt
#include <fstream>
#include <iostream>
#include <string>

#include "ads/hash_dict.hpp"
#include "cli_common.hpp"

int main(int argc, char** argv) {
    return cli::guarded([&] {
        if (argc != 2) {
            throw std::invalid_argument("usage: dict_cli <pairs-file> < keys");
        }
        std::ifstream file(argv[1]);
        if (!file) {
            throw std::runtime_error(std::string("cannot open ") + argv[1]);
        }
        ads::HashDict<std::string, std::string> dict;
        std::string key;
        std::string value;
        while (file >> key >> value) {
            dict.insert_or_assign(key, value);  // a repeated key keeps its last value
        }
        while (std::cin >> key) {
            const std::string* found = dict.find(key);
            std::cout << (found != nullptr ? *found : "-") << '\n';
        }
    });
}
