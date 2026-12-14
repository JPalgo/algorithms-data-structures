// FIFO queue backed by a growing circular buffer.
#pragma once

#include <algorithm>
#include <bit>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>

#include "detail/relocate.hpp"

namespace ads {

/// Circular-buffer queue.
///
/// The capacity is always zero or a power of two, so index wrap-around is a
/// bit mask, `(i + 1) & (capacity - 1)`, instead of a modulo. When the buffer
/// is full, the elements are copied into a buffer twice as large in logical
/// order (head at index 0), which also "unwraps" the ring. push/pop are
/// amortised O(1).
template <typename T>
class ArrayQueue {
public:
    using value_type = T;
    using size_type = std::size_t;

    ArrayQueue() = default;

    /// Reserves room for at least `initial_capacity` elements (rounded up to a power of two).
    explicit ArrayQueue(size_type initial_capacity) {
        if (initial_capacity > 0) {
            relocate(std::bit_ceil(initial_capacity));
        }
    }

    ArrayQueue(const ArrayQueue& other) {
        ArrayQueue copy;
        if (other.size_ > 0) {
            copy.relocate(std::bit_ceil(other.size_));
        }
        for (size_type i = 0; i < other.size_; ++i) {
            copy.push(other.at(i));
        }
        swap(copy);
    }

    ArrayQueue(ArrayQueue&& other) noexcept
        : data_(std::exchange(other.data_, nullptr)),
          capacity_(std::exchange(other.capacity_, 0)),
          head_(std::exchange(other.head_, 0)),
          size_(std::exchange(other.size_, 0)) {}

    ArrayQueue& operator=(ArrayQueue other) noexcept {
        swap(other);
        return *this;
    }

    ~ArrayQueue() {
        clear();
        release(data_, capacity_);
    }

    void swap(ArrayQueue& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(capacity_, other.capacity_);
        std::swap(head_, other.head_);
        std::swap(size_, other.size_);
    }

    void push(const T& value) { emplace(value); }
    void push(T&& value) { emplace(std::move(value)); }

    template <typename... Args>
    T& emplace(Args&&... args) {
        if (size_ == capacity_) {
            grow_and_emplace(std::forward<Args>(args)...);
            return data_[size_ - 1];
        }
        T* slot = data_ + physical(size_);
        std::construct_at(slot, std::forward<Args>(args)...);
        ++size_;
        return *slot;
    }

    /// Removes and returns the oldest element. Throws std::out_of_range if empty.
    T pop() {
        require_non_empty();
        T value = std::move(data_[head_]);
        std::destroy_at(data_ + head_);
        head_ = (head_ + 1) & (capacity_ - 1);
        --size_;
        return value;
    }

    T& front() {
        require_non_empty();
        return data_[head_];
    }

    const T& front() const {
        require_non_empty();
        return data_[head_];
    }

    T& back() {
        require_non_empty();
        return data_[physical(size_ - 1)];
    }

    const T& back() const {
        require_non_empty();
        return data_[physical(size_ - 1)];
    }

    /// Element at logical position `index` (0 is the front). Throws if out of range.
    T& at(size_type index) {
        check_index(index);
        return data_[physical(index)];
    }

    const T& at(size_type index) const {
        check_index(index);
        return data_[physical(index)];
    }

    size_type size() const noexcept { return size_; }
    size_type capacity() const noexcept { return capacity_; }
    bool empty() const noexcept { return size_ == 0; }

    void clear() noexcept {
        while (size_ > 0) {
            std::destroy_at(data_ + head_);
            head_ = (head_ + 1) & (capacity_ - 1);
            --size_;
        }
        head_ = 0;
    }

private:
    static constexpr size_type kMinCapacity = 8;

    static void release(T* data, size_type capacity) noexcept {
        if (data != nullptr) {
            std::allocator<T>{}.deallocate(data, capacity);
        }
    }

    // Maps a logical index to a slot in the ring. Only valid when capacity_ > 0.
    size_type physical(size_type logical) const noexcept {
        return (head_ + logical) & (capacity_ - 1);
    }

    void require_non_empty() const {
        if (size_ == 0) {
            throw std::out_of_range("ArrayQueue: empty queue");
        }
    }

    void check_index(size_type index) const {
        if (index >= size_) {
            throw std::out_of_range("ArrayQueue: index out of range");
        }
    }

    // Copies the logical sequence into `fresh`, head first. The ring is read as
    // at most two contiguous runs: [head_, end of buffer) and [0, wrapped part).
    void transfer_to(T* fresh) {
        const size_type first_run = std::min(size_, capacity_ - head_);
        detail::relocate_into(data_ + head_, first_run, fresh);
        try {
            detail::relocate_into(data_, size_ - first_run, fresh + first_run);
        } catch (...) {
            std::destroy(fresh, fresh + first_run);
            throw;
        }
    }

    void relocate(size_type new_capacity) {
        T* fresh = std::allocator<T>{}.allocate(new_capacity);
        try {
            transfer_to(fresh);
        } catch (...) {
            release(fresh, new_capacity);
            throw;
        }
        destroy_all();
        release(data_, capacity_);
        data_ = fresh;
        capacity_ = new_capacity;
        head_ = 0;
    }

    // Builds the new element before touching the old buffer so that `args` may
    // alias an element of the queue.
    template <typename... Args>
    void grow_and_emplace(Args&&... args) {
        const size_type new_capacity = capacity_ == 0 ? kMinCapacity : capacity_ * 2;
        T* fresh = std::allocator<T>{}.allocate(new_capacity);
        try {
            std::construct_at(fresh + size_, std::forward<Args>(args)...);
        } catch (...) {
            release(fresh, new_capacity);
            throw;
        }
        try {
            transfer_to(fresh);
        } catch (...) {
            std::destroy_at(fresh + size_);
            release(fresh, new_capacity);
            throw;
        }
        destroy_all();
        release(data_, capacity_);
        data_ = fresh;
        capacity_ = new_capacity;
        head_ = 0;
        ++size_;
    }

    void destroy_all() noexcept {
        for (size_type i = 0; i < size_; ++i) {
            std::destroy_at(data_ + physical(i));
        }
    }

    T* data_ = nullptr;
    size_type capacity_ = 0;
    size_type head_ = 0;
    size_type size_ = 0;
};

}  // namespace ads
