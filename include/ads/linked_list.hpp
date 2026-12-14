// Doubly linked list with a sentinel node and nearer-end indexed access.
#pragma once

#include <concepts>
#include <cstddef>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace ads {

/// Circular doubly linked list closed by a sentinel node.
///
/// * The sentinel sits between the last and the first element, so every real
///   node always has a non-null `prev` and `next`. Insertion and removal need
///   no special cases for the ends or for an empty list, and `end()` is simply
///   the address of the sentinel.
/// * The sentinel carries no value, which means `T` does not have to be
///   default-constructible.
/// * Indexed access (`at`, `insert_at`, `erase_at`) walks from whichever end is
///   closer, so it costs O(min(i, n - i)) instead of O(i).
template <typename T>
class DoublyLinkedList {
    struct Links {
        Links* prev;
        Links* next;
    };

    struct Node : Links {
        template <typename... Args>
        explicit Node(Args&&... args) : Links{nullptr, nullptr}, value(std::forward<Args>(args)...) {}

        T value;
    };

    template <bool Const>
    class Iter {
        using LinksPtr = std::conditional_t<Const, const Links*, Links*>;
        using NodePtr = std::conditional_t<Const, const Node*, Node*>;

    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = std::conditional_t<Const, const T*, T*>;
        using reference = std::conditional_t<Const, const T&, T&>;

        Iter() = default;
        explicit Iter(LinksPtr node) : node_(node) {}

        // Allows iterator -> const_iterator conversion.
        template <bool OtherConst>
            requires(Const && !OtherConst)
        Iter(const Iter<OtherConst>& other) : node_(other.node_) {}

        reference operator*() const { return static_cast<NodePtr>(node_)->value; }
        pointer operator->() const { return &static_cast<NodePtr>(node_)->value; }

        Iter& operator++() {
            node_ = node_->next;
            return *this;
        }
        Iter operator++(int) {
            Iter old = *this;
            ++*this;
            return old;
        }
        Iter& operator--() {
            node_ = node_->prev;
            return *this;
        }
        Iter operator--(int) {
            Iter old = *this;
            --*this;
            return old;
        }

        friend bool operator==(const Iter& a, const Iter& b) { return a.node_ == b.node_; }

    private:
        friend class DoublyLinkedList;
        template <bool>
        friend class Iter;

        LinksPtr node_ = nullptr;
    };

public:
    using value_type = T;
    using size_type = std::size_t;
    using iterator = Iter<false>;
    using const_iterator = Iter<true>;

    DoublyLinkedList() = default;

    // Delegating to the default constructor makes *this a fully constructed
    // object first, so its destructor frees the copied nodes if a copy throws.
    DoublyLinkedList(const DoublyLinkedList& other) : DoublyLinkedList() {
        for (const T& value : other) {
            push_back(value);
        }
    }

    DoublyLinkedList(DoublyLinkedList&& other) noexcept { adopt(other); }

    DoublyLinkedList& operator=(DoublyLinkedList other) noexcept {
        swap(other);
        return *this;
    }

    ~DoublyLinkedList() { clear(); }

    // The sentinel lives inside the list object, so nodes cannot simply be
    // re-pointed at a new owner: the neighbours of the sentinel must be
    // re-linked to the new sentinel address.
    void swap(DoublyLinkedList& other) noexcept {
        DoublyLinkedList tmp;
        tmp.adopt(*this);
        adopt(other);
        other.adopt(tmp);
    }

    // ---- ends -------------------------------------------------------------

    void push_front(const T& value) { emplace(begin(), value); }
    void push_front(T&& value) { emplace(begin(), std::move(value)); }
    void push_back(const T& value) { emplace(end(), value); }
    void push_back(T&& value) { emplace(end(), std::move(value)); }

    /// Removes and returns the first element. Throws std::out_of_range if empty.
    T pop_front() {
        require_non_empty();
        return unlink(sentinel_.next);
    }

    /// Removes and returns the last element. Throws std::out_of_range if empty.
    T pop_back() {
        require_non_empty();
        return unlink(sentinel_.prev);
    }

    T& front() {
        require_non_empty();
        return value_of(sentinel_.next);
    }
    const T& front() const {
        require_non_empty();
        return value_of(sentinel_.next);
    }
    T& back() {
        require_non_empty();
        return value_of(sentinel_.prev);
    }
    const T& back() const {
        require_non_empty();
        return value_of(sentinel_.prev);
    }

    // ---- positional access -------------------------------------------------

    /// Element at `index`; throws std::out_of_range if `index >= size()`.
    T& at(size_type index) { return value_of(node_at(index)); }
    const T& at(size_type index) const { return value_of(node_at(index)); }
    T& operator[](size_type index) { return at(index); }
    const T& operator[](size_type index) const { return at(index); }

    /// Inserts `value` so that it ends up at position `index` (0..size()).
    void insert_at(size_type index, const T& value) {
        if (index > size_) {
            throw std::out_of_range("DoublyLinkedList: insert position out of range");
        }
        // Inserting at size() means "before the sentinel", i.e. at the back.
        Links* before = index == size_ ? &sentinel_ : node_at(index);
        link_before(before, new Node(value));
    }

    /// Removes and returns the element at `index`.
    T erase_at(size_type index) { return unlink(node_at(index)); }

    // ---- iterator based modifiers -------------------------------------------

    template <typename... Args>
    iterator emplace(const_iterator pos, Args&&... args) {
        Links* before = const_cast<Links*>(pos.node_);
        Node* node = new Node(std::forward<Args>(args)...);
        link_before(before, node);
        return iterator(node);
    }

    iterator insert(const_iterator pos, const T& value) { return emplace(pos, value); }

    /// Erases the element at `pos` (must not be end()); returns the following position.
    iterator erase(const_iterator pos) {
        Links* node = const_cast<Links*>(pos.node_);
        if (node == &sentinel_) {
            throw std::out_of_range("DoublyLinkedList: cannot erase end()");
        }
        Links* following = node->next;
        unlink(node);
        return iterator(following);
    }

    // ---- searching ------------------------------------------------------------

    /// Index of the first element equal to `value`, if any.
    std::optional<size_type> find(const T& value) const
        requires std::equality_comparable<T>
    {
        size_type index = 0;
        for (const Links* n = sentinel_.next; n != &sentinel_; n = n->next, ++index) {
            if (value_of(n) == value) {
                return index;
            }
        }
        return std::nullopt;
    }

    /// Removes every element equal to `value`; returns how many were removed.
    /// `value` may refer to an element of this list.
    size_type remove(const T& value)
        requires std::equality_comparable<T>
    {
        size_type removed = 0;
        Links* aliased = nullptr;  // the node `value` lives in, if any: freed last
        Links* n = sentinel_.next;
        while (n != &sentinel_) {
            Links* next = n->next;
            if (value_of(n) == value) {
                if (&value_of(n) == &value) {
                    aliased = n;
                } else {
                    unlink(n);
                    ++removed;
                }
            }
            n = next;
        }
        if (aliased != nullptr) {
            unlink(aliased);
            ++removed;
        }
        return removed;
    }

    /// Replaces the first element equal to `from` with `to`; false if there is none.
    bool replace_first(const T& from, const T& to)
        requires std::equality_comparable<T>
    {
        for (Links* n = sentinel_.next; n != &sentinel_; n = n->next) {
            if (value_of(n) == from) {
                value_of(n) = to;
                return true;
            }
        }
        return false;
    }

    // ---- observers --------------------------------------------------------------

    size_type size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }

    void clear() noexcept {
        Links* n = sentinel_.next;
        while (n != &sentinel_) {
            Links* next = n->next;
            delete static_cast<Node*>(n);
            n = next;
        }
        reset();
    }

    iterator begin() noexcept { return iterator(sentinel_.next); }
    iterator end() noexcept { return iterator(&sentinel_); }
    const_iterator begin() const noexcept { return const_iterator(sentinel_.next); }
    const_iterator end() const noexcept { return const_iterator(&sentinel_); }
    const_iterator cbegin() const noexcept { return begin(); }
    const_iterator cend() const noexcept { return end(); }

private:
    static T& value_of(Links* node) { return static_cast<Node*>(node)->value; }
    static const T& value_of(const Links* node) { return static_cast<const Node*>(node)->value; }

    void require_non_empty() const {
        if (size_ == 0) {
            throw std::out_of_range("DoublyLinkedList: empty list");
        }
    }

    // Walks from the nearer end of the list.
    Links* node_at(size_type index) {
        if (index >= size_) {
            throw std::out_of_range("DoublyLinkedList: index out of range");
        }
        if (index < size_ / 2) {
            Links* n = sentinel_.next;
            for (size_type i = 0; i < index; ++i) {
                n = n->next;
            }
            return n;
        }
        Links* n = sentinel_.prev;
        for (size_type i = size_ - 1; i > index; --i) {
            n = n->prev;
        }
        return n;
    }

    const Links* node_at(size_type index) const {
        return const_cast<DoublyLinkedList*>(this)->node_at(index);
    }

    void link_before(Links* position, Node* node) noexcept {
        node->prev = position->prev;
        node->next = position;
        position->prev->next = node;
        position->prev = node;
        ++size_;
    }

    // Detaches `node`, frees it and returns its value. The value is moved out
    // first: if that move throws, the list is left untouched. (Returning the
    // local relies on copy elision; a throwing move constructor at that point
    // is the usual price of a pop() that returns by value.)
    T unlink(Links* node) {
        Node* owned = static_cast<Node*>(node);
        T value = std::move(owned->value);
        node->prev->next = node->next;
        node->next->prev = node->prev;
        --size_;
        delete owned;
        return value;
    }

    void reset() noexcept {
        sentinel_.prev = sentinel_.next = &sentinel_;
        size_ = 0;
    }

    // Takes over all nodes of `other`; requires *this to be empty.
    void adopt(DoublyLinkedList& other) noexcept {
        if (other.size_ == 0) {
            return;
        }
        sentinel_.next = other.sentinel_.next;
        sentinel_.prev = other.sentinel_.prev;
        sentinel_.next->prev = &sentinel_;
        sentinel_.prev->next = &sentinel_;
        size_ = other.size_;
        other.reset();
    }

    Links sentinel_{&sentinel_, &sentinel_};
    size_type size_ = 0;
};

}  // namespace ads
