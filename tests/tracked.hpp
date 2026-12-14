// Element type that counts live instances, used to catch leaks, double
// destruction and lost elements in container tests.
#pragma once

#include <cstddef>

struct Tracked {
    static inline std::ptrdiff_t live = 0;

    int value;

    explicit Tracked(int v = 0) : value(v) { ++live; }
    Tracked(const Tracked& other) : value(other.value) { ++live; }
    Tracked(Tracked&& other) noexcept : value(other.value) {
        other.value = -1;
        ++live;
    }
    Tracked& operator=(const Tracked&) = default;
    Tracked& operator=(Tracked&& other) noexcept {
        value = other.value;
        other.value = -1;
        return *this;
    }
    ~Tracked() { --live; }

    friend bool operator==(const Tracked& a, const Tracked& b) { return a.value == b.value; }
};

// Copy-only element whose copy constructor can be told to throw, to check that
// containers stay consistent (and leak nothing) when growth fails half-way.
struct Fragile {
    static inline std::ptrdiff_t live = 0;
    static inline int copies_until_throw = -1;  // negative: never throw

    int value;

    explicit Fragile(int v = 0) : value(v) { ++live; }
    Fragile(const Fragile& other) : value(other.value) {
        if (copies_until_throw == 0) {
            copies_until_throw = -1;
            throw 42;
        }
        if (copies_until_throw > 0) {
            --copies_until_throw;
        }
        ++live;
    }
    Fragile& operator=(const Fragile&) = default;
    ~Fragile() { --live; }
};
