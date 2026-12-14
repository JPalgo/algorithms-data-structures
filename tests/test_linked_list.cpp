#include <algorithm>
#include <iterator>
#include <memory>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "ads/linked_list.hpp"
#include "test_framework.hpp"
#include "tracked.hpp"

namespace {

template <typename T>
std::vector<T> contents(const ads::DoublyLinkedList<T>& list) {
    return std::vector<T>(list.begin(), list.end());
}

// Walks backwards through the links to check that prev pointers mirror next pointers.
template <typename T>
std::vector<T> contents_reversed(const ads::DoublyLinkedList<T>& list) {
    std::vector<T> result;
    for (auto it = list.end(); it != list.begin();) {
        --it;
        result.push_back(*it);
    }
    std::reverse(result.begin(), result.end());
    return result;
}

}  // namespace

TEST_CASE(list_empty_list_behaviour) {
    ads::DoublyLinkedList<int> list;
    CHECK(list.empty());
    CHECK_EQ(list.size(), 0);
    CHECK(list.begin() == list.end());
    CHECK_THROWS_AS(list.pop_front(), std::out_of_range);
    CHECK_THROWS_AS(list.pop_back(), std::out_of_range);
    CHECK_THROWS_AS(list.front(), std::out_of_range);
    CHECK_THROWS_AS(list.back(), std::out_of_range);
    CHECK_THROWS_AS(list.at(0), std::out_of_range);
    CHECK_THROWS_AS(list.erase_at(0), std::out_of_range);
    CHECK_THROWS_AS(list.insert_at(1, 5), std::out_of_range);
    CHECK(!list.find(3).has_value());
    CHECK_EQ(list.remove(3), 0);
    CHECK(!list.replace_first(1, 2));
    list.clear();  // clearing an empty list is a no-op
    CHECK(list.empty());
}

TEST_CASE(list_push_pop_at_both_ends) {
    ads::DoublyLinkedList<int> list;
    list.push_back(2);
    list.push_back(3);
    list.push_front(1);
    list.push_front(0);
    CHECK((contents(list) == std::vector<int>{0, 1, 2, 3}));
    CHECK((contents_reversed(list) == std::vector<int>{0, 1, 2, 3}));
    CHECK_EQ(list.front(), 0);
    CHECK_EQ(list.back(), 3);
    CHECK_EQ(list.pop_front(), 0);
    CHECK_EQ(list.pop_back(), 3);
    CHECK_EQ(list.pop_back(), 2);
    CHECK_EQ(list.pop_back(), 1);
    CHECK(list.empty());
    list.push_front(9);  // the sentinel is wired correctly again after emptying
    CHECK_EQ(list.back(), 9);
    CHECK_EQ(list.pop_front(), 9);
}

TEST_CASE(list_indexed_access_reaches_every_position) {
    ads::DoublyLinkedList<int> list;
    for (int i = 0; i < 11; ++i) {
        list.push_back(i * 10);
    }
    // Positions in both halves exercise the walk from the front and from the back.
    for (std::size_t i = 0; i < list.size(); ++i) {
        CHECK_EQ(list.at(i), static_cast<int>(i) * 10);
        CHECK_EQ(list[i], static_cast<int>(i) * 10);
    }
    CHECK_THROWS_AS(list.at(11), std::out_of_range);
    list.at(10) = -1;
    CHECK_EQ(list.back(), -1);
}

TEST_CASE(list_insert_and_erase_by_index) {
    ads::DoublyLinkedList<int> list;
    list.insert_at(0, 1);  // into an empty list
    list.insert_at(1, 3);  // at the end
    list.insert_at(1, 2);  // in the middle
    list.insert_at(0, 0);  // at the front
    CHECK((contents(list) == std::vector<int>{0, 1, 2, 3}));
    CHECK_THROWS_AS(list.insert_at(5, 9), std::out_of_range);
    CHECK_EQ(list.erase_at(1), 1);
    CHECK_EQ(list.erase_at(2), 3);
    CHECK_EQ(list.erase_at(0), 0);
    CHECK((contents(list) == std::vector<int>{2}));
    CHECK_THROWS_AS(list.erase_at(1), std::out_of_range);
}

TEST_CASE(list_find_remove_and_replace) {
    ads::DoublyLinkedList<int> list;
    for (int x : {5, 1, 5, 2, 5}) {
        list.push_back(x);
    }
    CHECK_EQ(list.find(5).value(), 0);
    CHECK_EQ(list.find(2).value(), 3);
    CHECK(!list.find(7).has_value());
    CHECK(list.replace_first(5, 8));
    CHECK((contents(list) == std::vector<int>{8, 1, 5, 2, 5}));
    CHECK_EQ(list.remove(5), 2);
    CHECK((contents(list) == std::vector<int>{8, 1, 2}));
    CHECK_EQ(list.remove(5), 0);
}

TEST_CASE(list_iterators_support_standard_algorithms) {
    ads::DoublyLinkedList<int> list;
    for (int x : {4, 2, 9, 7}) {
        list.push_back(x);
    }
    CHECK_EQ(*std::max_element(list.begin(), list.end()), 9);
    CHECK_EQ(std::distance(list.begin(), list.end()), 4);
    CHECK_EQ(std::count(list.begin(), list.end(), 2), 1);

    auto it = list.begin();
    ++it;
    it = list.insert(it, 100);  // inserts before the second element
    CHECK_EQ(*it, 100);
    it = list.erase(it);        // returns the element after the erased one
    CHECK_EQ(*it, 2);
    CHECK_THROWS_AS(list.erase(list.end()), std::out_of_range);
    CHECK((contents(list) == std::vector<int>{4, 2, 9, 7}));

    for (int& x : list) {
        x *= 2;
    }
    const auto& const_list = list;
    ads::DoublyLinkedList<int>::const_iterator cit = list.begin();  // iterator -> const_iterator
    CHECK_EQ(*cit, 8);
    CHECK_EQ(const_list.front(), 8);
    CHECK_EQ(const_list.at(3), 14);
}

TEST_CASE(list_matches_vector_model_under_random_operations) {
    ads::DoublyLinkedList<int> list;
    std::vector<int> model;
    std::mt19937 rng(3);
    for (int step = 0; step < 6000; ++step) {
        const int op = static_cast<int>(rng() % 8);
        const int x = static_cast<int>(rng() % 10);
        const std::size_t pos = rng() % (model.size() + 1);
        switch (op) {
            case 0:
                list.push_front(x);
                model.insert(model.begin(), x);
                break;
            case 1:
                list.push_back(x);
                model.push_back(x);
                break;
            case 2:
                list.insert_at(pos, x);
                model.insert(model.begin() + static_cast<std::ptrdiff_t>(pos), x);
                break;
            case 3:
                if (!model.empty()) {
                    const std::size_t i = pos % model.size();
                    CHECK_EQ(list.erase_at(i), model[i]);
                    model.erase(model.begin() + static_cast<std::ptrdiff_t>(i));
                }
                break;
            case 4:
                if (!model.empty()) {
                    CHECK_EQ(list.pop_front(), model.front());
                    model.erase(model.begin());
                }
                break;
            case 5:
                if (!model.empty()) {
                    CHECK_EQ(list.pop_back(), model.back());
                    model.pop_back();
                }
                break;
            case 6: {
                const auto it = std::find(model.begin(), model.end(), x);
                const std::optional<std::size_t> expected =
                    it == model.end() ? std::nullopt : std::optional<std::size_t>(it - model.begin());
                CHECK(list.find(x) == expected);
                break;
            }
            default: {
                const auto new_end = std::remove(model.begin(), model.end(), x);
                const auto removed = static_cast<std::size_t>(model.end() - new_end);
                model.erase(new_end, model.end());
                CHECK_EQ(list.remove(x), removed);
                break;
            }
        }
        CHECK_EQ(list.size(), model.size());
        if (step % 50 == 0) {  // full structural comparison, forwards and backwards
            CHECK(contents(list) == model);
            CHECK(contents_reversed(list) == model);
        }
    }
}

TEST_CASE(list_copy_move_and_swap) {
    ads::DoublyLinkedList<std::string> a;
    a.push_back("x");
    a.push_back("y");
    a.push_back("z");

    ads::DoublyLinkedList<std::string> copy(a);
    a.pop_front();
    CHECK_EQ(copy.size(), 3);
    CHECK_EQ(copy.front(), std::string("x"));

    ads::DoublyLinkedList<std::string> moved(std::move(copy));
    CHECK(copy.empty());  // NOLINT: moved-from list is valid and empty
    CHECK((contents_reversed(moved) == std::vector<std::string>{"x", "y", "z"}));
    copy.push_back("still usable");  // the moved-from sentinel was reset properly
    CHECK_EQ(copy.back(), std::string("still usable"));

    ads::DoublyLinkedList<std::string> empty;
    moved.swap(empty);  // swap with an empty list in both directions
    CHECK(moved.empty());
    CHECK_EQ(empty.size(), 3);
    empty.swap(a);
    CHECK_EQ(empty.size(), 2);
    CHECK_EQ(a.size(), 3);
    CHECK((contents_reversed(a) == std::vector<std::string>{"x", "y", "z"}));

    auto& alias = a;
    a = alias;  // self-assignment
    CHECK_EQ(a.size(), 3);
    a = empty;
    CHECK((contents(a) == std::vector<std::string>{"y", "z"}));
}

TEST_CASE(list_works_with_move_only_and_non_default_constructible_types) {
    struct NoDefault {
        explicit NoDefault(int v) : value(v) {}
        int value;
    };
    ads::DoublyLinkedList<NoDefault> list;
    list.push_back(NoDefault(1));  // the sentinel holds no T, so T need not be default-constructible
    CHECK_EQ(list.front().value, 1);

    ads::DoublyLinkedList<std::unique_ptr<int>> owners;
    owners.push_back(std::make_unique<int>(1));
    owners.push_front(std::make_unique<int>(0));
    owners.emplace(owners.end(), std::make_unique<int>(2));
    CHECK_EQ(*owners.pop_front(), 0);
    CHECK_EQ(owners.size(), 2);
    auto moved = std::move(owners);
    CHECK_EQ(*moved.back(), 2);
}

TEST_CASE(list_destroys_every_element_exactly_once) {
    {
        ads::DoublyLinkedList<Tracked> list;
        for (int i = 0; i < 50; ++i) {
            list.push_back(Tracked(i));
        }
        list.pop_front();
        list.erase_at(10);
        auto copy = list;
        auto moved = std::move(copy);
        CHECK_EQ(Tracked::live, 96);
    }
    CHECK_EQ(Tracked::live, 0);
}

TEST_CASE(list_remove_accepts_a_reference_to_one_of_its_own_elements) {
    ads::DoublyLinkedList<std::string> list;
    for (const char* word : {"long-enough-to-defeat-the-small-string-optimisation", "x", "long-enough-to-defeat-the-small-string-optimisation"}) {
        list.push_back(word);
    }
    CHECK_EQ(list.remove(list.front()), 2);  // the argument is freed together with the matching nodes
    CHECK_EQ(list.size(), 1);
    CHECK_EQ(list.front(), std::string("x"));

    ads::DoublyLinkedList<int> numbers;
    for (int x : {4, 4, 4}) {
        numbers.push_back(x);
    }
    CHECK_EQ(numbers.remove(numbers.back()), 3);
    CHECK(numbers.empty());
}

TEST_CASE(list_copy_constructor_does_not_leak_when_an_element_copy_throws) {
    for (int fail_after = 0; fail_after < 5; ++fail_after) {
        {
            ads::DoublyLinkedList<Fragile> list;
            for (int i = 0; i < 5; ++i) {
                list.emplace(list.end(), i);
            }
            Fragile::copies_until_throw = fail_after;
            CHECK_THROWS_AS(ads::DoublyLinkedList<Fragile>{list}, int);
            Fragile::copies_until_throw = -1;
            CHECK_EQ(list.size(), 5);
        }
        CHECK_EQ(Fragile::live, 0);
    }
}

namespace {

// Copyable element whose move constructor can be told to throw.
struct ThrowingMove {
    static inline bool throw_on_move = false;

    int value;

    explicit ThrowingMove(int v) : value(v) {}
    ThrowingMove(const ThrowingMove&) = default;
    ThrowingMove(ThrowingMove&& other) : value(other.value) {
        if (throw_on_move) {
            throw 7;
        }
    }
    ThrowingMove& operator=(const ThrowingMove&) = default;
};

}  // namespace

TEST_CASE(list_removal_leaves_the_list_intact_when_moving_the_value_out_throws) {
    ads::DoublyLinkedList<ThrowingMove> list;
    for (int i = 0; i < 4; ++i) {
        list.emplace(list.end(), i);
    }

    ThrowingMove::throw_on_move = true;
    CHECK_THROWS_AS(list.pop_front(), int);
    CHECK_THROWS_AS(list.pop_back(), int);
    CHECK_THROWS_AS(list.erase_at(1), int);
    ThrowingMove::throw_on_move = false;

    CHECK_EQ(list.size(), 4);
    std::vector<int> forward;
    for (const ThrowingMove& item : list) {
        forward.push_back(item.value);
    }
    CHECK((forward == std::vector<int>{0, 1, 2, 3}));
    CHECK_EQ(list.pop_front().value, 0);
    CHECK_EQ(list.erase_at(1).value, 2);
    CHECK_EQ(list.size(), 2);
}
