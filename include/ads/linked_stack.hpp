// LIFO stack backed by a singly linked list.
#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace ads {

/// Stack where each element lives in its own heap node; the top is the list head.
///
/// push/pop are worst-case O(1) (no reallocation), at the cost of one
/// allocation per element and poor cache locality.
template <typename T>
class LinkedStack {
public:
    using value_type = T;
    using size_type = std::size_t;

    LinkedStack() = default;

    LinkedStack(const LinkedStack& other) {
        LinkedStack copy;
        Node** tail = &copy.top_;
        for (const Node* n = other.top_; n != nullptr; n = n->next) {
            *tail = new Node(nullptr, n->value);
            tail = &(*tail)->next;
            ++copy.size_;
        }
        swap(copy);
    }

    LinkedStack(LinkedStack&& other) noexcept
        : top_(std::exchange(other.top_, nullptr)), size_(std::exchange(other.size_, 0)) {}

    LinkedStack& operator=(LinkedStack other) noexcept {
        swap(other);
        return *this;
    }

    ~LinkedStack() { clear(); }

    void swap(LinkedStack& other) noexcept {
        std::swap(top_, other.top_);
        std::swap(size_, other.size_);
    }

    void push(const T& value) { emplace(value); }
    void push(T&& value) { emplace(std::move(value)); }

    template <typename... Args>
    T& emplace(Args&&... args) {
        top_ = new Node(top_, std::forward<Args>(args)...);
        ++size_;
        return top_->value;
    }

    /// Removes and returns the top element. Throws std::out_of_range if empty.
    T pop() {
        require_non_empty();
        Node* node = top_;
        T value = std::move(node->value);
        top_ = node->next;
        delete node;
        --size_;
        return value;
    }

    T& top() {
        require_non_empty();
        return top_->value;
    }

    const T& top() const {
        require_non_empty();
        return top_->value;
    }

    size_type size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }

    void clear() noexcept {
        // Iterative on purpose: recursive node destructors would overflow the
        // call stack for long lists.
        while (top_ != nullptr) {
            Node* next = top_->next;
            delete top_;
            top_ = next;
        }
        size_ = 0;
    }

private:
    struct Node {
        template <typename... Args>
        explicit Node(Node* next_node, Args&&... args)
            : value(std::forward<Args>(args)...), next(next_node) {}

        T value;
        Node* next;
    };

    void require_non_empty() const {
        if (top_ == nullptr) {
            throw std::out_of_range("LinkedStack: empty stack");
        }
    }

    Node* top_ = nullptr;
    size_type size_ = 0;
};

}  // namespace ads
