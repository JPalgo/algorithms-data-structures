// LIFO stack backed by a contiguous, geometrically growing buffer.
#pragma once

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <utility>

#include "detail/relocate.hpp"

namespace ads {

/// Stack stored in a single heap array.
///
/// push/pop are amortised O(1); the buffer doubles when it is full. Storage is
/// raw (uninitialised) memory, so `T` does not need to be default-constructible.
template <typename T>
class ArrayStack {
public:
    using value_type = T;
    using size_type = std::size_t;

    ArrayStack() = default;

    explicit ArrayStack(size_type initial_capacity) {
        reserve(initial_capacity);
    }

    ArrayStack(const ArrayStack& other) {
        ArrayStack copy;
        copy.reserve(other.size_);
        for (size_type i = 0; i < other.size_; ++i) {
            copy.push(other.data_[i]);
        }
        swap(copy);
    }

    ArrayStack(ArrayStack&& other) noexcept
        : data_(std::exchange(other.data_, nullptr)),
          size_(std::exchange(other.size_, 0)),
          capacity_(std::exchange(other.capacity_, 0)) {}

    ArrayStack& operator=(ArrayStack other) noexcept {
        swap(other);
        return *this;
    }

    ~ArrayStack() {
        clear();
        release(data_, capacity_);
    }

    void swap(ArrayStack& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    void push(const T& value) { emplace(value); }
    void push(T&& value) { emplace(std::move(value)); }

    template <typename... Args>
    T& emplace(Args&&... args) {
        if (size_ == capacity_) {
            grow_and_emplace(std::forward<Args>(args)...);
        } else {
            std::construct_at(data_ + size_, std::forward<Args>(args)...);
            ++size_;
        }
        return data_[size_ - 1];
    }

    /// Removes and returns the top element. Throws std::out_of_range if empty.
    T pop() {
        require_non_empty();
        T value = std::move(data_[size_ - 1]);
        std::destroy_at(data_ + size_ - 1);
        --size_;
        return value;
    }

    T& top() {
        require_non_empty();
        return data_[size_ - 1];
    }

    const T& top() const {
        require_non_empty();
        return data_[size_ - 1];
    }

    size_type size() const noexcept { return size_; }
    size_type capacity() const noexcept { return capacity_; }
    bool empty() const noexcept { return size_ == 0; }

    void clear() noexcept {
        std::destroy(data_, data_ + size_);
        size_ = 0;
    }

    void reserve(size_type new_capacity) {
        if (new_capacity > capacity_) {
            relocate(new_capacity);
        }
    }

private:
    static constexpr size_type kMinCapacity = 8;

    static void release(T* data, size_type capacity) noexcept {
        if (data != nullptr) {
            std::allocator<T>{}.deallocate(data, capacity);
        }
    }

    void require_non_empty() const {
        if (size_ == 0) {
            throw std::out_of_range("ArrayStack: empty stack");
        }
    }

    // Moves the existing elements into a fresh buffer of `new_capacity`.
    void relocate(size_type new_capacity) {
        T* fresh = std::allocator<T>{}.allocate(new_capacity);
        try {
            detail::relocate_into(data_, size_, fresh);
        } catch (...) {
            release(fresh, new_capacity);
            throw;
        }
        std::destroy(data_, data_ + size_);
        release(data_, capacity_);
        data_ = fresh;
        capacity_ = new_capacity;
    }

    // The new element is built first: `args` may refer to an element that lives
    // in the old buffer (e.g. `s.push(s.top())`).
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
            detail::relocate_into(data_, size_, fresh);
        } catch (...) {
            std::destroy_at(fresh + size_);
            release(fresh, new_capacity);
            throw;
        }
        std::destroy(data_, data_ + size_);
        release(data_, capacity_);
        data_ = fresh;
        capacity_ = new_capacity;
        ++size_;
    }

    T* data_ = nullptr;
    size_type size_ = 0;
    size_type capacity_ = 0;
};

}  // namespace ads
