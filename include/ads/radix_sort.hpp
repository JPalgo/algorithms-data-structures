// Least-significant-digit radix sort with queue buckets.
#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "linked_queue.hpp"

namespace ads {

/// Sorts a vector of integers in ascending order with LSD radix sort (base 10).
///
/// Each pass distributes the elements into ten FIFO queues by one decimal digit
/// and concatenates the queues. FIFO order makes every pass stable, which is
/// what lets later (more significant) passes keep the work of earlier ones.
///
/// Negative numbers need no special case: the digits are taken from the offset
/// `value - min`, which is non-negative and order-preserving. The number of
/// passes is therefore the number of decimal digits d of `max - min`. Time
/// O(d * (n + 10)); extra memory O(n) for the queue nodes.
template <std::integral T>
    requires(!std::same_as<T, bool>)
void radix_sort(std::vector<T>& values) {
    using Key = std::uintmax_t;

    if (values.size() < 2) {
        return;
    }
    const auto [min_it, max_it] = std::minmax_element(values.begin(), values.end());
    // Unsigned wrap-around arithmetic gives the exact difference even when
    // `min` is negative or the range spans the whole width of the type.
    const Key min_value = static_cast<Key>(*min_it);
    const Key max_offset = static_cast<Key>(*max_it) - min_value;
    auto offset_of = [min_value](T value) { return static_cast<Key>(value) - min_value; };

    LinkedQueue<T> buckets[10];
    Key divisor = 1;
    while (true) {
        for (const T value : values) {
            buckets[(offset_of(value) / divisor) % 10].push(value);
        }
        std::size_t out = 0;
        for (auto& bucket : buckets) {
            while (!bucket.empty()) {
                values[out++] = bucket.pop();
            }
        }
        // Stop before `divisor * 10` could overflow or exceed the largest offset.
        if (max_offset / divisor < 10) {
            break;
        }
        divisor *= 10;
    }
}

}  // namespace ads
