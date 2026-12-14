// Binary heap, priority queue and in-place heap sort.
#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <iterator>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ads {

namespace detail {

// All heap routines work on a 0-based implicit tree: the children of node i are
// 2i+1 and 2i+2, its parent is (i-1)/2. `before(a, b)` is true when `a` has to
// be closer to the root than `b`.

template <typename It, typename Before>
void sift_up(It first, std::size_t index, Before& before) {
    while (index > 0) {
        const std::size_t parent = (index - 1) / 2;
        if (!before(first[index], first[parent])) {
            break;
        }
        std::iter_swap(first + index, first + parent);
        index = parent;
    }
}

template <typename It, typename Before>
void sift_down(It first, std::size_t index, std::size_t size, Before& before) {
    while (true) {
        const std::size_t left = 2 * index + 1;
        if (left >= size) {
            break;
        }
        std::size_t best = left;
        if (left + 1 < size && before(first[left + 1], first[left])) {
            best = left + 1;
        }
        if (!before(first[best], first[index])) {
            break;
        }
        std::iter_swap(first + index, first + best);
        index = best;
    }
}

// Floyd's bottom-up construction: O(n) instead of O(n log n) for n pushes.
template <typename It, typename Before>
void make_heap(It first, std::size_t size, Before& before) {
    for (std::size_t i = size / 2; i-- > 0;) {
        sift_down(first, i, size, before);
    }
}

}  // namespace detail

/// Binary heap used as a priority queue.
///
/// `Compare(a, b)` answers "should `a` leave the queue before `b`?". With the
/// default `std::less` the smallest element is on top (a min-heap), the usual
/// choice for Dijkstra and event queues. Pass `std::greater` for a max-heap.
///
/// push and pop are O(log n), top is O(1), building from a range is O(n).
template <typename T, typename Compare = std::less<T>>
class BinaryHeap {
public:
    using value_type = T;
    using size_type = std::size_t;

    BinaryHeap() = default;
    explicit BinaryHeap(Compare compare) : compare_(std::move(compare)) {}

    template <typename InputIt>
    BinaryHeap(InputIt first, InputIt last, Compare compare = Compare())
        : items_(first, last), compare_(std::move(compare)) {
        detail::make_heap(items_.begin(), items_.size(), compare_);
    }

    void push(const T& value) { emplace(value); }
    void push(T&& value) { emplace(std::move(value)); }

    template <typename... Args>
    void emplace(Args&&... args) {
        items_.emplace_back(std::forward<Args>(args)...);
        detail::sift_up(items_.begin(), items_.size() - 1, compare_);
    }

    /// The element that would be popped next. Throws std::out_of_range if empty.
    const T& top() const {
        require_non_empty();
        return items_.front();
    }

    /// Removes and returns the top element. Throws std::out_of_range if empty.
    T pop() {
        require_non_empty();
        T result = std::move(items_.front());
        if (items_.size() > 1) {
            items_.front() = std::move(items_.back());
            items_.pop_back();
            detail::sift_down(items_.begin(), 0, items_.size(), compare_);
        } else {
            items_.pop_back();
        }
        return result;
    }

    size_type size() const noexcept { return items_.size(); }
    bool empty() const noexcept { return items_.empty(); }
    void clear() noexcept { items_.clear(); }
    void reserve(size_type n) { items_.reserve(n); }

private:
    void require_non_empty() const {
        if (items_.empty()) {
            throw std::out_of_range("BinaryHeap: empty heap");
        }
    }

    std::vector<T> items_;
    Compare compare_{};
};

/// Alias for readers who look for the abstract data type by name.
template <typename T, typename Compare = std::less<T>>
using PriorityQueue = BinaryHeap<T, Compare>;

/// Sorts [first, last) in place with heap sort: O(n log n) worst case, O(1)
/// extra memory, not stable. Elements end up ordered so that `comp(a, b)`
/// holds for earlier `a` and later `b` (ascending for the default `std::less`).
template <typename RandomIt, typename Compare = std::less<>>
void heap_sort(RandomIt first, RandomIt last, Compare comp = Compare()) {
    const auto count = static_cast<std::size_t>(last - first);
    if (count < 2) {
        return;
    }
    // A max-heap w.r.t. `comp` keeps the element that must go last at the root.
    auto before = [&comp](const auto& a, const auto& b) { return comp(b, a); };
    detail::make_heap(first, count, before);
    for (std::size_t end = count - 1; end > 0; --end) {
        std::iter_swap(first, first + end);
        detail::sift_down(first, 0, end, before);
    }
}

}  // namespace ads
