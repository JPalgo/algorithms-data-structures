// Hash table with separate chaining and automatic rehashing.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ads {

/// Dictionary mapping unique keys to values.
///
/// * Collisions are resolved by chaining: every bucket is a singly linked list.
/// * The bucket count is a power of two, so the bucket index is a bit mask. To
///   keep that safe with weak hash functions (e.g. the identity hash of
///   integers), the user hash is scrambled with a 64-bit finaliser first.
/// * Each node caches its scrambled hash, so growing the table only re-links
///   nodes: no key is re-hashed, copied or moved.
/// * The table doubles whenever the load factor would exceed 1, which keeps
///   chains short and gives amortised O(1) insert, find and erase.
template <typename K, typename V, typename Hash = std::hash<K>, typename KeyEqual = std::equal_to<K>>
class HashDict {
public:
    using key_type = K;
    using mapped_type = V;
    using size_type = std::size_t;

    HashDict() = default;

    explicit HashDict(size_type bucket_hint, Hash hash = Hash(), KeyEqual equal = KeyEqual())
        : hash_(std::move(hash)), equal_(std::move(equal)) {
        buckets_.assign(round_up_buckets(bucket_hint), nullptr);
    }

    HashDict(const HashDict& other) : HashDict(other.buckets_.size(), other.hash_, other.equal_) {
        other.for_each([this](const K& key, const V& value) { insert_or_assign(key, value); });
    }

    HashDict(HashDict&& other) noexcept
        : buckets_(std::exchange(other.buckets_, {})),
          size_(std::exchange(other.size_, 0)),
          hash_(std::move(other.hash_)),
          equal_(std::move(other.equal_)) {}

    HashDict& operator=(HashDict other) noexcept {
        swap(other);
        return *this;
    }

    ~HashDict() { clear(); }

    void swap(HashDict& other) noexcept {
        std::swap(buckets_, other.buckets_);
        std::swap(size_, other.size_);
        std::swap(hash_, other.hash_);
        std::swap(equal_, other.equal_);
    }

    /// Inserts a new pair if `key` is absent. Returns true if it was inserted;
    /// an existing value is left untouched.
    bool insert(const K& key, V value) {
        const std::size_t h = scramble(key);
        if (find_node(key, h) != nullptr) {
            return false;
        }
        add_node(key, std::move(value), h);
        return true;
    }

    /// Inserts or overwrites. Returns true if a new pair was created.
    bool insert_or_assign(const K& key, V value) {
        const std::size_t h = scramble(key);
        if (Node* node = find_node(key, h)) {
            node->entry.second = std::move(value);
            return false;
        }
        add_node(key, std::move(value), h);
        return true;
    }

    /// Pointer to the value for `key`, or nullptr if there is none.
    V* find(const K& key) {
        Node* node = find_node(key, scramble(key));
        return node != nullptr ? &node->entry.second : nullptr;
    }

    const V* find(const K& key) const {
        const Node* node = find_node(key, scramble(key));
        return node != nullptr ? &node->entry.second : nullptr;
    }

    bool contains(const K& key) const { return find(key) != nullptr; }

    /// Value for `key`; throws std::out_of_range if absent.
    V& at(const K& key) {
        V* value = find(key);
        if (value == nullptr) {
            throw std::out_of_range("HashDict: key not found");
        }
        return *value;
    }

    const V& at(const K& key) const {
        const V* value = find(key);
        if (value == nullptr) {
            throw std::out_of_range("HashDict: key not found");
        }
        return *value;
    }

    /// Value for `key`, default-constructing it first if absent.
    V& operator[](const K& key) {
        const std::size_t h = scramble(key);
        if (Node* node = find_node(key, h)) {
            return node->entry.second;
        }
        return add_node(key, V(), h)->entry.second;
    }

    /// Removes `key`; returns whether it was present.
    bool erase(const K& key) {
        if (buckets_.empty()) {
            return false;
        }
        const std::size_t h = scramble(key);
        Node** link = &buckets_[h & (buckets_.size() - 1)];
        while (*link != nullptr) {
            Node* node = *link;
            if (node->hash == h && equal_(node->entry.first, key)) {
                *link = node->next;
                delete node;
                --size_;
                return true;
            }
            link = &node->next;
        }
        return false;
    }

    /// Calls `visit(key, value)` for every pair, in unspecified order.
    template <typename F>
    void for_each(F&& visit) {
        for (Node* head : buckets_) {
            for (Node* n = head; n != nullptr; n = n->next) {
                visit(n->entry.first, n->entry.second);
            }
        }
    }

    template <typename F>
    void for_each(F&& visit) const {
        for (const Node* head : buckets_) {
            for (const Node* n = head; n != nullptr; n = n->next) {
                visit(n->entry.first, n->entry.second);
            }
        }
    }

    size_type size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }
    size_type bucket_count() const noexcept { return buckets_.size(); }

    double load_factor() const noexcept {
        return buckets_.empty() ? 0.0 : static_cast<double>(size_) / static_cast<double>(buckets_.size());
    }

    /// Length of the longest chain; a quick health check for the hash function.
    size_type longest_chain() const noexcept {
        size_type longest = 0;
        for (const Node* head : buckets_) {
            size_type length = 0;
            for (const Node* n = head; n != nullptr; n = n->next) {
                ++length;
            }
            longest = length > longest ? length : longest;
        }
        return longest;
    }

    /// Removes all pairs; the bucket array is kept.
    void clear() noexcept {
        for (Node*& head : buckets_) {
            while (head != nullptr) {
                Node* next = head->next;
                delete head;
                head = next;
            }
        }
        size_ = 0;
    }

private:
    static constexpr size_type kMinBuckets = 8;

    struct Node {
        Node(Node* next_node, std::size_t scrambled, const K& key, V&& value)
            : next(next_node), hash(scrambled), entry(key, std::move(value)) {}

        Node* next;
        std::size_t hash;
        std::pair<const K, V> entry;
    };

    static size_type round_up_buckets(size_type hint) {
        size_type n = kMinBuckets;
        while (n < hint) {
            n *= 2;
        }
        return n;
    }

    // MurmurHash3 fmix64 finaliser (public domain), applied to the user hash.
    std::size_t scramble(const K& key) const {
        std::uint64_t x = static_cast<std::uint64_t>(hash_(key));
        x ^= x >> 33;
        x *= 0xff51afd7ed558ccdULL;
        x ^= x >> 33;
        x *= 0xc4ceb9fe1a85ec53ULL;
        x ^= x >> 33;
        return static_cast<std::size_t>(x);
    }

    Node* find_node(const K& key, std::size_t h) const {
        if (buckets_.empty()) {
            return nullptr;
        }
        for (Node* n = buckets_[h & (buckets_.size() - 1)]; n != nullptr; n = n->next) {
            if (n->hash == h && equal_(n->entry.first, key)) {
                return n;
            }
        }
        return nullptr;
    }

    Node* add_node(const K& key, V&& value, std::size_t h) {
        if (buckets_.empty()) {
            buckets_.assign(kMinBuckets, nullptr);
        } else if (size_ + 1 > buckets_.size()) {
            rehash(buckets_.size() * 2);
        }
        Node*& head = buckets_[h & (buckets_.size() - 1)];
        head = new Node(head, h, key, std::move(value));
        ++size_;
        return head;
    }

    void rehash(size_type new_bucket_count) {
        std::vector<Node*> fresh(new_bucket_count, nullptr);
        for (Node* head : buckets_) {
            while (head != nullptr) {
                Node* next = head->next;
                Node*& target = fresh[head->hash & (new_bucket_count - 1)];
                head->next = target;
                target = head;
                head = next;
            }
        }
        buckets_ = std::move(fresh);
    }

    std::vector<Node*> buckets_;
    size_type size_ = 0;
    [[no_unique_address]] Hash hash_{};
    [[no_unique_address]] KeyEqual equal_{};
};

}  // namespace ads
