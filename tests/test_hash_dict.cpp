#include <cctype>
#include <cstddef>
#include <functional>
#include <map>
#include <random>
#include <stdexcept>
#include <string>
#include <unordered_map>

#include "ads/hash_dict.hpp"
#include "test_framework.hpp"
#include "tracked.hpp"

namespace {

// Worst case for a hash table: every key lands in the same bucket.
struct ConstantHash {
    std::size_t operator()(int) const { return 7; }
};

}  // namespace

TEST_CASE(dict_basic_insert_find_erase) {
    ads::HashDict<std::string, int> dict;
    CHECK(dict.empty());
    CHECK(dict.find("a") == nullptr);
    CHECK(!dict.contains("a"));
    CHECK(!dict.erase("a"));

    CHECK(dict.insert("a", 1));
    CHECK(dict.insert("b", 2));
    CHECK(!dict.insert("a", 99));  // insert never overwrites
    CHECK_EQ(dict.size(), 2);
    CHECK_EQ(*dict.find("a"), 1);
    CHECK_EQ(dict.at("b"), 2);
    CHECK_THROWS_AS(dict.at("zzz"), std::out_of_range);

    CHECK(!dict.insert_or_assign("a", 10));  // existing key: assign
    CHECK(dict.insert_or_assign("c", 3));    // new key: insert
    CHECK_EQ(dict.at("a"), 10);
    CHECK_EQ(dict.size(), 3);

    CHECK(dict.erase("a"));
    CHECK(!dict.contains("a"));
    CHECK(!dict.erase("a"));
    CHECK_EQ(dict.size(), 2);
}

TEST_CASE(dict_subscript_default_constructs_and_returns_a_reference) {
    ads::HashDict<std::string, int> counts;
    for (const char* word : {"to", "be", "or", "not", "to", "be"}) {
        ++counts[word];
    }
    CHECK_EQ(counts.at("to"), 2);
    CHECK_EQ(counts.at("be"), 2);
    CHECK_EQ(counts.at("or"), 1);
    CHECK_EQ(counts.size(), 4);
}

TEST_CASE(dict_grows_and_keeps_every_entry) {
    ads::HashDict<int, int> dict;
    for (int i = 0; i < 10000; ++i) {
        CHECK(dict.insert(i, i * 2));
    }
    CHECK_EQ(dict.size(), 10000);
    CHECK(dict.load_factor() <= 1.0);
    CHECK(dict.bucket_count() >= 10000);
    for (int i = 0; i < 10000; ++i) {
        CHECK_EQ(dict.at(i), i * 2);
    }
    // Sequential integers hash to themselves with std::hash; the scrambling step
    // must still spread them, so chains stay short.
    CHECK(dict.longest_chain() < 16);
}

TEST_CASE(dict_matches_unordered_map_under_random_operations) {
    ads::HashDict<int, int> dict;
    std::unordered_map<int, int> model;
    std::mt19937 rng(4);
    for (int step = 0; step < 50000; ++step) {
        const int key = static_cast<int>(rng() % 500);
        const int value = static_cast<int>(rng() % 100000);
        switch (rng() % 4) {
            case 0:
                CHECK_EQ(dict.insert(key, value), model.emplace(key, value).second);
                break;
            case 1:
                CHECK_EQ(dict.insert_or_assign(key, value), model.insert_or_assign(key, value).second);
                break;
            case 2:
                CHECK_EQ(dict.erase(key), model.erase(key) == 1);
                break;
            default: {
                const auto it = model.find(key);
                const int* found = dict.find(key);
                CHECK_EQ(found != nullptr, it != model.end());
                if (found != nullptr && it != model.end()) {
                    CHECK_EQ(*found, it->second);
                }
                break;
            }
        }
        CHECK_EQ(dict.size(), model.size());
    }
    std::map<int, int> seen;
    dict.for_each([&](const int& k, int v) { seen[k] = v; });
    CHECK_EQ(seen.size(), model.size());
    for (const auto& [k, v] : model) {
        CHECK_EQ(seen.at(k), v);
    }
}

TEST_CASE(dict_stays_correct_with_a_degenerate_hash_function) {
    ads::HashDict<int, int, ConstantHash> dict;
    for (int i = 0; i < 300; ++i) {
        dict.insert(i, -i);
    }
    CHECK_EQ(dict.longest_chain(), 300);  // everything collides, but lookups still work
    for (int i = 0; i < 300; ++i) {
        CHECK_EQ(dict.at(i), -i);
    }
    for (int i = 0; i < 300; i += 2) {
        CHECK(dict.erase(i));
    }
    CHECK_EQ(dict.size(), 150);
    CHECK(!dict.contains(100));
    CHECK(dict.contains(101));
}

TEST_CASE(dict_custom_equality_and_case_insensitive_keys) {
    struct LowerHash {
        std::size_t operator()(const std::string& s) const {
            std::string lower = s;
            for (char& c : lower) {
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }
            return std::hash<std::string>{}(lower);
        }
    };
    struct LowerEqual {
        bool operator()(const std::string& a, const std::string& b) const {
            return LowerHash{}(a) == LowerHash{}(b);
        }
    };
    ads::HashDict<std::string, int, LowerHash, LowerEqual> dict;
    dict.insert("Apple", 1);
    CHECK(!dict.insert("APPLE", 2));
    CHECK_EQ(dict.at("apple"), 1);
}

TEST_CASE(dict_copy_move_swap_and_clear) {
    ads::HashDict<int, std::string> a;
    for (int i = 0; i < 100; ++i) {
        a.insert(i, std::to_string(i));
    }
    ads::HashDict<int, std::string> copy(a);
    a.erase(5);
    CHECK_EQ(copy.size(), 100);
    CHECK_EQ(copy.at(5), std::string("5"));

    ads::HashDict<int, std::string> moved(std::move(copy));
    CHECK(copy.empty());  // NOLINT
    copy.insert(1, "reused after move");
    CHECK_EQ(copy.at(1), std::string("reused after move"));
    CHECK_EQ(moved.size(), 100);

    moved.swap(a);
    CHECK_EQ(moved.size(), 99);
    CHECK_EQ(a.size(), 100);

    auto& alias = a;
    a = alias;  // self-assignment must be harmless
    CHECK_EQ(a.size(), 100);
    a.clear();
    CHECK(a.empty());
    CHECK(a.find(3) == nullptr);
    a.insert(3, "x");
    CHECK_EQ(a.at(3), std::string("x"));
}

TEST_CASE(dict_destroys_every_value_exactly_once) {
    {
        ads::HashDict<int, Tracked> dict;
        for (int i = 0; i < 200; ++i) {
            dict.insert(i, Tracked(i));
        }
        for (int i = 0; i < 200; i += 3) {
            dict.erase(i);
        }
        auto copy = dict;
        dict.insert_or_assign(1, Tracked(-5));
        CHECK(Tracked::live > 0);
    }
    CHECK_EQ(Tracked::live, 0);
}
