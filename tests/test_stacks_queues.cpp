#include <deque>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "ads/array_queue.hpp"
#include "ads/array_stack.hpp"
#include "ads/linked_queue.hpp"
#include "ads/linked_stack.hpp"
#include "test_framework.hpp"
#include "tracked.hpp"

namespace {

// ---- stacks: the same behaviour is required from both implementations ----------

template <typename Stack>
void check_stack_basics() {
    Stack s;
    CHECK(s.empty());
    CHECK_EQ(s.size(), 0);
    CHECK_THROWS_AS(s.pop(), std::out_of_range);
    CHECK_THROWS_AS(s.top(), std::out_of_range);

    for (int i = 0; i < 100; ++i) {
        s.push(i);
        CHECK_EQ(s.top(), i);
    }
    CHECK_EQ(s.size(), 100);
    for (int i = 99; i >= 0; --i) {
        CHECK_EQ(s.pop(), i);
    }
    CHECK(s.empty());
    CHECK_THROWS_AS(s.pop(), std::out_of_range);

    s.push(7);  // still usable after being emptied
    CHECK_EQ(s.pop(), 7);
}

template <typename Stack>
void check_stack_against_model() {
    Stack s;
    std::vector<int> model;
    std::mt19937 rng(1);
    for (int step = 0; step < 20000; ++step) {
        if (model.empty() || rng() % 3 != 0) {
            const int x = static_cast<int>(rng() % 1000);
            s.push(x);
            model.push_back(x);
        } else {
            CHECK_EQ(s.pop(), model.back());
            model.pop_back();
        }
        CHECK_EQ(s.size(), model.size());
    }
}

template <typename Stack>
void check_stack_copy_move_swap() {
    Stack a;
    for (int i = 0; i < 20; ++i) {
        a.push(i);
    }
    Stack copy(a);
    CHECK_EQ(copy.size(), 20);
    a.push(99);  // the copy is independent
    CHECK_EQ(copy.top(), 19);
    CHECK_EQ(a.top(), 99);

    Stack moved(std::move(copy));
    CHECK(copy.empty());  // NOLINT: a moved-from container is valid and empty
    CHECK_EQ(moved.size(), 20);

    Stack assigned;
    assigned.push(-1);
    assigned = moved;
    CHECK_EQ(assigned.size(), 20);
    CHECK_EQ(assigned.top(), 19);

    assigned.swap(a);
    CHECK_EQ(assigned.top(), 99);
    CHECK_EQ(a.top(), 19);

    auto& alias = a;
    a = alias;  // self-assignment must be harmless
    CHECK_EQ(a.size(), 20);
}

}  // namespace

TEST_CASE(array_stack_basics) { check_stack_basics<ads::ArrayStack<int>>(); }
TEST_CASE(linked_stack_basics) { check_stack_basics<ads::LinkedStack<int>>(); }
TEST_CASE(array_stack_matches_vector_model) { check_stack_against_model<ads::ArrayStack<int>>(); }
TEST_CASE(linked_stack_matches_vector_model) { check_stack_against_model<ads::LinkedStack<int>>(); }
TEST_CASE(array_stack_copy_move_swap) { check_stack_copy_move_swap<ads::ArrayStack<int>>(); }
TEST_CASE(linked_stack_copy_move_swap) { check_stack_copy_move_swap<ads::LinkedStack<int>>(); }

TEST_CASE(array_stack_non_trivial_types) {
    ads::ArrayStack<std::string> strings;
    strings.push("alpha");
    strings.emplace(3, 'x');
    CHECK_EQ(strings.pop(), std::string("xxx"));
    CHECK_EQ(strings.pop(), std::string("alpha"));

    ads::ArrayStack<std::unique_ptr<int>> owners;  // move-only element type
    for (int i = 0; i < 50; ++i) {
        owners.push(std::make_unique<int>(i));
    }
    CHECK_EQ(*owners.pop(), 49);
    CHECK_EQ(owners.size(), 49);
}

TEST_CASE(linked_stack_non_trivial_types) {
    ads::LinkedStack<std::string> strings;
    strings.push("alpha");
    strings.emplace(3, 'x');
    CHECK_EQ(strings.pop(), std::string("xxx"));
    CHECK_EQ(strings.pop(), std::string("alpha"));

    ads::LinkedStack<std::unique_ptr<int>> owners;
    for (int i = 0; i < 50; ++i) {
        owners.push(std::make_unique<int>(i));
    }
    CHECK_EQ(*owners.pop(), 49);
}

TEST_CASE(array_stack_push_of_own_element_survives_growth) {
    ads::ArrayStack<std::string> s;
    s.push("first-element-long-enough-to-defeat-small-string-optimisation");
    while (s.size() < s.capacity()) {  // fill up so that the next push reallocates
        s.push(s.top());
    }
    s.push(s.top());  // the argument lives in the buffer that is being replaced
    CHECK_EQ(s.top(), s.pop());
    CHECK_EQ(s.top(), std::string("first-element-long-enough-to-defeat-small-string-optimisation"));
}

TEST_CASE(array_stack_growth_is_geometric) {
    ads::ArrayStack<int> s;
    std::size_t reallocations = 0;
    std::size_t last_capacity = s.capacity();
    for (int i = 0; i < 100000; ++i) {
        s.push(i);
        if (s.capacity() != last_capacity) {
            ++reallocations;
            last_capacity = s.capacity();
        }
    }
    CHECK(reallocations <= 20);  // doubling: log2(100000 / 8) + 1 steps
    CHECK(s.capacity() >= 100000);

    ads::ArrayStack<int> reserved(50);
    CHECK_EQ(reserved.capacity(), 50);
    CHECK(reserved.empty());
}

TEST_CASE(containers_destroy_every_element_exactly_once) {
    {
        ads::ArrayStack<Tracked> a;
        ads::LinkedStack<Tracked> b;
        ads::ArrayQueue<Tracked> c;
        ads::LinkedQueue<Tracked> d;
        for (int i = 0; i < 100; ++i) {
            a.emplace(i);
            b.emplace(i);
            c.emplace(i);
            d.emplace(i);
        }
        for (int i = 0; i < 30; ++i) {
            a.pop();
            b.pop();
            c.pop();
            d.pop();
        }
        auto a2 = a;
        auto b2 = b;
        auto c2 = c;
        auto d2 = d;
        CHECK(Tracked::live > 0);
    }
    CHECK_EQ(Tracked::live, 0);
}

TEST_CASE(array_containers_are_exception_safe_when_growth_throws) {
    for (int fail_after = 0; fail_after < 8; ++fail_after) {
        {
            ads::ArrayStack<Fragile> s;
            for (int i = 0; i < 8; ++i) {
                s.emplace(i);
            }
            Fragile::copies_until_throw = fail_after;  // the next push must reallocate
            CHECK_THROWS_AS(s.emplace(8), int);
            Fragile::copies_until_throw = -1;
            CHECK_EQ(s.size(), 8);
            for (int i = 7; i >= 0; --i) {
                CHECK_EQ(s.top().value, i);
                s.pop();
            }
        }
        {
            ads::ArrayQueue<Fragile> q;
            for (int i = 0; i < 8; ++i) {
                q.emplace(i);
            }
            Fragile::copies_until_throw = fail_after;
            CHECK_THROWS_AS(q.emplace(8), int);
            Fragile::copies_until_throw = -1;
            CHECK_EQ(q.size(), 8);
            CHECK_EQ(q.front().value, 0);
            CHECK_EQ(q.back().value, 7);
        }
        CHECK_EQ(Fragile::live, 0);
    }
}

// ---- queues ---------------------------------------------------------------------

namespace {

template <typename Queue>
void check_queue_basics() {
    Queue q;
    CHECK(q.empty());
    CHECK_THROWS_AS(q.pop(), std::out_of_range);
    CHECK_THROWS_AS(q.front(), std::out_of_range);
    CHECK_THROWS_AS(q.back(), std::out_of_range);

    for (int i = 0; i < 100; ++i) {
        q.push(i);
        CHECK_EQ(q.back(), i);
        CHECK_EQ(q.front(), 0);
    }
    CHECK_EQ(q.size(), 100);
    for (int i = 0; i < 100; ++i) {
        CHECK_EQ(q.pop(), i);
    }
    CHECK(q.empty());
    CHECK_THROWS_AS(q.pop(), std::out_of_range);

    q.push(5);
    CHECK_EQ(q.pop(), 5);
    CHECK(q.empty());
}

template <typename Queue>
void check_queue_against_model() {
    Queue q;
    std::deque<int> model;
    std::mt19937 rng(2);
    for (int step = 0; step < 30000; ++step) {
        // Alternating phases keep the head moving around the ring while the size
        // oscillates, which exercises wrap-around and growth in every state.
        const bool grow_phase = (step / 500) % 2 == 0;
        if (model.empty() || (grow_phase ? rng() % 4 != 0 : rng() % 4 == 0)) {
            const int x = static_cast<int>(rng() % 1000);
            q.push(x);
            model.push_back(x);
        } else {
            CHECK_EQ(q.pop(), model.front());
            model.pop_front();
        }
        CHECK_EQ(q.size(), model.size());
        CHECK_EQ(q.empty(), model.empty());
        if (!model.empty()) {
            CHECK_EQ(q.front(), model.front());
            CHECK_EQ(q.back(), model.back());
        }
    }
}

template <typename Queue>
void check_queue_copy_move_swap() {
    Queue a;
    for (int i = 0; i < 20; ++i) {
        a.push(i);
    }
    for (int i = 0; i < 5; ++i) {
        a.pop();
        a.push(100 + i);  // make the ring wrap before copying
    }
    Queue copy(a);
    a.push(-1);
    CHECK_EQ(copy.size(), 20);
    CHECK_EQ(copy.front(), 5);
    CHECK_EQ(copy.back(), 104);

    Queue moved(std::move(copy));
    CHECK(copy.empty());  // NOLINT
    CHECK_EQ(moved.size(), 20);

    Queue assigned;
    assigned = moved;
    CHECK_EQ(assigned.front(), 5);
    assigned.swap(a);
    CHECK_EQ(assigned.back(), -1);
    CHECK_EQ(a.back(), 104);
    auto& alias = a;
    a = alias;  // self-assignment must be harmless
    CHECK_EQ(a.size(), 20);
}

}  // namespace

TEST_CASE(array_queue_basics) { check_queue_basics<ads::ArrayQueue<int>>(); }
TEST_CASE(linked_queue_basics) { check_queue_basics<ads::LinkedQueue<int>>(); }
TEST_CASE(array_queue_matches_deque_model) { check_queue_against_model<ads::ArrayQueue<int>>(); }
TEST_CASE(linked_queue_matches_deque_model) { check_queue_against_model<ads::LinkedQueue<int>>(); }
TEST_CASE(array_queue_copy_move_swap) { check_queue_copy_move_swap<ads::ArrayQueue<int>>(); }
TEST_CASE(linked_queue_copy_move_swap) { check_queue_copy_move_swap<ads::LinkedQueue<int>>(); }

TEST_CASE(array_queue_capacity_is_a_power_of_two) {
    ads::ArrayQueue<int> q;
    CHECK_EQ(q.capacity(), 0);
    for (int i = 0; i < 1000; ++i) {
        q.push(i);
        const std::size_t c = q.capacity();
        CHECK(c != 0 && (c & (c - 1)) == 0);  // the mask trick depends on this
    }
    ads::ArrayQueue<int> sized(10);
    CHECK_EQ(sized.capacity(), 16);
}

TEST_CASE(array_queue_growth_keeps_order_when_the_ring_is_wrapped) {
    ads::ArrayQueue<int> q(8);
    for (int i = 0; i < 8; ++i) {
        q.push(i);
    }
    for (int i = 0; i < 6; ++i) {
        q.pop();  // head is now at slot 6
    }
    for (int i = 8; i < 14; ++i) {
        q.push(i);  // tail wraps around to slot 5; the buffer is full again
    }
    CHECK_EQ(q.size(), 8);
    CHECK_EQ(q.capacity(), 8);
    q.push(14);  // forces growth while wrapped
    CHECK_EQ(q.capacity(), 16);
    for (int expected = 6; expected <= 14; ++expected) {
        CHECK_EQ(q.pop(), expected);
    }
    CHECK(q.empty());
}

TEST_CASE(array_queue_indexed_access) {
    ads::ArrayQueue<int> q;
    for (int i = 0; i < 12; ++i) {
        q.push(i);
    }
    q.pop();
    q.pop();
    CHECK_EQ(q.at(0), 2);
    CHECK_EQ(q.at(9), 11);
    CHECK_THROWS_AS(q.at(10), std::out_of_range);
}

TEST_CASE(queues_with_non_trivial_types) {
    ads::ArrayQueue<std::unique_ptr<int>> a;
    ads::LinkedQueue<std::unique_ptr<int>> b;
    for (int i = 0; i < 40; ++i) {
        a.push(std::make_unique<int>(i));
        b.push(std::make_unique<int>(i));
    }
    CHECK_EQ(*a.pop(), 0);
    CHECK_EQ(*b.pop(), 0);

    ads::ArrayQueue<std::string> s;
    s.push(std::string(40, 'a'));
    s.push(s.front());  // argument aliases an element while the ring grows
    for (int i = 0; i < 20; ++i) {
        s.push(s.front());
    }
    CHECK_EQ(s.back(), std::string(40, 'a'));
}
