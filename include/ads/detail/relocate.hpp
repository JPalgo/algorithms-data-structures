// Helper shared by the array-backed containers.
#pragma once

#include <cstddef>
#include <memory>
#include <type_traits>

namespace ads::detail {

/// Constructs copies of [from, from + count) in the uninitialised storage at
/// `to`, moving when that cannot throw (or when the type is move-only) and
/// copying otherwise, like std::vector does. If a constructor throws, the
/// elements already built at `to` are destroyed before the exception leaves.
/// The source elements are left alive for the caller to destroy.
template <typename T>
T* relocate_into(T* from, std::size_t count, T* to) {
    if constexpr (std::is_nothrow_move_constructible_v<T> || !std::is_copy_constructible_v<T>) {
        return std::uninitialized_move(from, from + count, to);
    } else {
        return std::uninitialized_copy(from, from + count, to);
    }
}

}  // namespace ads::detail
