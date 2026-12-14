// FIFO queue backed by a singly linked list with head and tail pointers.
#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace ads {

/// Queue of heap nodes: enqueue at the tail, dequeue at the head, both O(1)
/// in the worst case. Used by radix_sort as the per-digit bucket.
template <typename T>
class LinkedQueue {
public:
    using value_type = T;
    using size_type = std::size_t;

    LinkedQueue() = default;

    LinkedQueue(const LinkedQueue& other) {
        LinkedQueue copy;
        for (const Node* n = other.head_; n != nullptr; n = n->next) {
            copy.push(n->value);
        }
        swap(copy);
    }

    LinkedQueue(LinkedQueue&& other) noexcept
        : head_(std::exchange(other.head_, nullptr)),
          tail_(std::exchange(other.tail_, nullptr)),
          size_(std::exchange(other.size_, 0)) {}

    LinkedQueue& operator=(LinkedQueue other) noexcept {
        swap(other);
        return *this;
    }

    ~LinkedQueue() { clear(); }

    void swap(LinkedQueue& other) noexcept {
        std::swap(head_, other.head_);
        std::swap(tail_, other.tail_);
        std::swap(size_, other.size_);
    }

    void push(const T& value) { emplace(value); }
    void push(T&& value) { emplace(std::move(value)); }

    template <typename... Args>
    T& emplace(Args&&... args) {
        Node* node = new Node(std::forward<Args>(args)...);
        if (tail_ == nullptr) {
            head_ = node;
        } else {
            tail_->next = node;
        }
        tail_ = node;
        ++size_;
        return node->value;
    }

    /// Removes and returns the oldest element. Throws std::out_of_range if empty.
    T pop() {
        require_non_empty();
        Node* node = head_;
        T value = std::move(node->value);
        head_ = node->next;
        if (head_ == nullptr) {
            tail_ = nullptr;
        }
        delete node;
        --size_;
        return value;
    }

    T& front() {
        require_non_empty();
        return head_->value;
    }

    const T& front() const {
        require_non_empty();
        return head_->value;
    }

    T& back() {
        require_non_empty();
        return tail_->value;
    }

    const T& back() const {
        require_non_empty();
        return tail_->value;
    }

    size_type size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }

    void clear() noexcept {
        while (head_ != nullptr) {
            Node* next = head_->next;
            delete head_;
            head_ = next;
        }
        tail_ = nullptr;
        size_ = 0;
    }

private:
    struct Node {
        template <typename... Args>
        explicit Node(Args&&... args) : value(std::forward<Args>(args)...) {}

        T value;
        Node* next = nullptr;
    };

    void require_non_empty() const {
        if (head_ == nullptr) {
            throw std::out_of_range("LinkedQueue: empty queue");
        }
    }

    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    size_type size_ = 0;
};

}  // namespace ads
