#include <algorithm>
#include <functional>
#include <limits>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "ads/binary_heap.hpp"
#include "ads/radix_sort.hpp"
#include "test_framework.hpp"
#include "tracked.hpp"

TEST_CASE(heap_pops_in_ascending_order_by_default) {
    ads::BinaryHeap<int> heap;
    CHECK(heap.empty());
    CHECK_THROWS_AS(heap.top(), std::out_of_range);
    CHECK_THROWS_AS(heap.pop(), std::out_of_range);

    for (int x : {5, 3, 10, 1, 4, 1}) {
        heap.push(x);
    }
    CHECK_EQ(heap.size(), 6);
    CHECK_EQ(heap.top(), 1);
    std::vector<int> out;
    while (!heap.empty()) {
        out.push_back(heap.pop());
    }
    CHECK((out == std::vector<int>{1, 1, 3, 4, 5, 10}));
    CHECK_THROWS_AS(heap.pop(), std::out_of_range);
}

TEST_CASE(heap_with_greater_is_a_max_heap) {
    ads::BinaryHeap<int, std::greater<int>> heap;
    for (int x : {5, 3, 10, 1}) {
        heap.push(x);
    }
    CHECK_EQ(heap.pop(), 10);
    CHECK_EQ(heap.pop(), 5);
}

TEST_CASE(heap_matches_sorted_order_for_random_input) {
    std::mt19937 rng(5);
    ads::BinaryHeap<int> heap;
    std::vector<int> model;
    for (int step = 0; step < 20000; ++step) {
        if (model.empty() || rng() % 5 < 3) {
            const int x = static_cast<int>(rng() % 1000);
            heap.push(x);
            model.push_back(x);
        } else {
            const auto smallest = std::min_element(model.begin(), model.end());
            CHECK_EQ(heap.pop(), *smallest);
            model.erase(smallest);
        }
        CHECK_EQ(heap.size(), model.size());
        if (!model.empty()) {
            CHECK_EQ(heap.top(), *std::min_element(model.begin(), model.end()));
        }
    }
}

TEST_CASE(heap_built_from_a_range_uses_bottom_up_construction) {
    std::mt19937 rng(6);
    std::vector<int> values(1000);
    for (int& v : values) {
        v = static_cast<int>(rng() % 500);
    }
    ads::BinaryHeap<int> heap(values.begin(), values.end());
    std::sort(values.begin(), values.end());
    for (const int expected : values) {
        CHECK_EQ(heap.pop(), expected);
    }
    CHECK(heap.empty());
}

TEST_CASE(heap_orders_pairs_and_move_only_values) {
    ads::PriorityQueue<std::pair<int, std::string>> tasks;
    tasks.push({3, "write"});
    tasks.push({1, "plan"});
    tasks.push({2, "build"});
    CHECK_EQ(tasks.pop().second, std::string("plan"));
    CHECK_EQ(tasks.pop().second, std::string("build"));

    auto by_value = [](const std::unique_ptr<int>& a, const std::unique_ptr<int>& b) { return *a < *b; };
    ads::BinaryHeap<std::unique_ptr<int>, decltype(by_value)> heap(by_value);
    for (int x : {4, 2, 8, 6}) {
        heap.push(std::make_unique<int>(x));
    }
    CHECK_EQ(*heap.pop(), 2);
    CHECK_EQ(*heap.pop(), 4);
    heap.clear();
    CHECK(heap.empty());
}

TEST_CASE(heap_destroys_every_element_exactly_once) {
    {
        ads::BinaryHeap<Tracked, decltype([](const Tracked& a, const Tracked& b) { return a.value < b.value; })>
            heap;
        for (int i = 0; i < 100; ++i) {
            heap.emplace(100 - i);
        }
        heap.pop();
    }
    CHECK_EQ(Tracked::live, 0);
}

TEST_CASE(heap_sort_sorts_random_inputs_of_every_small_size) {
    std::mt19937 rng(7);
    for (std::size_t n = 0; n < 80; ++n) {
        std::vector<int> values(n);
        for (int& v : values) {
            v = static_cast<int>(rng() % 20);  // many duplicates
        }
        std::vector<int> expected = values;
        std::sort(expected.begin(), expected.end());
        ads::heap_sort(values.begin(), values.end());
        CHECK(values == expected);
    }
}

TEST_CASE(heap_sort_handles_special_shapes_and_comparators) {
    std::vector<int> sorted{1, 2, 3, 4, 5, 6, 7, 8, 9};
    ads::heap_sort(sorted.begin(), sorted.end());
    CHECK((sorted == std::vector<int>{1, 2, 3, 4, 5, 6, 7, 8, 9}));

    std::vector<int> reversed{9, 8, 7, 6, 5, 4, 3, 2, 1};
    ads::heap_sort(reversed.begin(), reversed.end());
    CHECK((reversed == std::vector<int>{1, 2, 3, 4, 5, 6, 7, 8, 9}));

    std::vector<int> same(50, 3);
    ads::heap_sort(same.begin(), same.end());
    CHECK((same == std::vector<int>(50, 3)));

    std::vector<std::string> words{"pear", "fig", "apple", "banana"};
    ads::heap_sort(words.begin(), words.end(), std::greater<>());
    CHECK((words == std::vector<std::string>{"pear", "fig", "banana", "apple"}));

    std::vector<int> big(100000);
    std::mt19937 rng(8);
    for (int& v : big) {
        v = static_cast<int>(rng());
    }
    std::vector<int> expected = big;
    std::sort(expected.begin(), expected.end());
    ads::heap_sort(big.begin(), big.end());
    CHECK(big == expected);
}

TEST_CASE(heap_sort_sorts_a_sub_range_only) {
    std::vector<int> values{9, 8, 7, 3, 2, 1, 0};
    ads::heap_sort(values.begin() + 2, values.begin() + 6);
    CHECK((values == std::vector<int>{9, 8, 1, 2, 3, 7, 0}));
}

// ---- radix sort -------------------------------------------------------------------

namespace {

template <typename T>
void check_radix_matches_std_sort(unsigned seed) {
    std::mt19937_64 rng(seed);
    for (std::size_t n : {std::size_t{0}, std::size_t{1}, std::size_t{2}, std::size_t{17}, std::size_t{5000}}) {
        std::vector<T> values(n);
        for (T& v : values) {
            v = static_cast<T>(rng());
        }
        if (n >= 4) {  // always include the extreme values
            values[0] = std::numeric_limits<T>::max();
            values[1] = std::numeric_limits<T>::min();
            values[2] = 0;
        }
        std::vector<T> expected = values;
        std::sort(expected.begin(), expected.end());
        ads::radix_sort(values);
        CHECK(values == expected);
    }
}

}  // namespace

TEST_CASE(radix_sort_matches_std_sort_for_all_integer_widths) {
    check_radix_matches_std_sort<unsigned char>(1);
    check_radix_matches_std_sort<std::uint16_t>(2);
    check_radix_matches_std_sort<std::uint32_t>(3);
    check_radix_matches_std_sort<std::uint64_t>(4);
    check_radix_matches_std_sort<std::int8_t>(5);
    check_radix_matches_std_sort<std::int16_t>(6);
    check_radix_matches_std_sort<std::int32_t>(7);
    check_radix_matches_std_sort<std::int64_t>(8);
}

TEST_CASE(radix_sort_pass_count_depends_on_the_value_range_not_the_type) {
    // Same ordering result for a narrow range sitting far from zero, and for
    // ranges that touch the limits of the type.
    std::vector<std::int64_t> far{1000000000000LL, 1000000000042LL, 1000000000007LL, 1000000000000LL};
    ads::radix_sort(far);
    CHECK((far == std::vector<std::int64_t>{1000000000000LL, 1000000000000LL, 1000000000007LL, 1000000000042LL}));

    std::vector<std::int64_t> wide{std::numeric_limits<std::int64_t>::max(), -1, std::numeric_limits<std::int64_t>::min(), 0};
    ads::radix_sort(wide);
    CHECK((wide == std::vector<std::int64_t>{std::numeric_limits<std::int64_t>::min(), -1, 0, std::numeric_limits<std::int64_t>::max()}));

    std::vector<std::int8_t> bytes{127, -128, 0, -1, 1};
    ads::radix_sort(bytes);
    CHECK((bytes == std::vector<std::int8_t>{-128, -1, 0, 1, 127}));
}

TEST_CASE(radix_sort_small_examples) {
    std::vector<int> v{170, 45, 75, 90, 802, 24, 2, 66};
    ads::radix_sort(v);
    CHECK((v == std::vector<int>{2, 24, 45, 66, 75, 90, 170, 802}));

    std::vector<int> mixed{3, -1, 0, -100, 100, -2, 2};
    ads::radix_sort(mixed);
    CHECK((mixed == std::vector<int>{-100, -2, -1, 0, 2, 3, 100}));

    std::vector<unsigned> zeros(10, 0);
    ads::radix_sort(zeros);
    CHECK((zeros == std::vector<unsigned>(10, 0)));

    std::vector<unsigned> powers{1000000000, 1, 10, 100000, 100, 999999999};
    ads::radix_sort(powers);
    CHECK((powers == std::vector<unsigned>{1, 10, 100, 100000, 999999999, 1000000000}));
}
