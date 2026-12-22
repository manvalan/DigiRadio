// uses-cert: stamp-file GOLD F8A6-72D0-290A-ABD8
/// @file
/// A list of fixed capacity that says when it drops an item.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <span>

#include "radio/scan_types.hpp"

namespace radio {

/// Whether an added item was kept.
using ListStatus = ScanCompleteness;

/// At most N items, in the order they were added. No allocation.
// uses-cert: stamp GOLD 4D3E-5F39-72A4-4ACB
template <typename T, std::size_t N>
class FixedList {
public:
    /// Adds an item; Incomplete, and the item dropped, when full.
    // uses-cert: stamp GOLD 8E53-8F1E-853B-D52B
    [[nodiscard]] ListStatus append(const T& item) noexcept
    {
        if (size_ == N) {
            return ScanCompleteness::Incomplete;
        }
        items_[size_++] = item;
        return ScanCompleteness::Complete;
    }

    /// Items held.
    // uses-cert: stamp GOLD A97C-8AFB-D4E4-D16F
    [[nodiscard]] std::size_t size() const noexcept { return size_; }

    /// The item at a place below size().
    // uses-cert: stamp GOLD D396-F23F-65AE-79AB
    [[nodiscard]] const T& at(std::size_t place) const noexcept
    {
        return *items_[place];
    }

    /// Replaces the item at a place below size().
    // uses-cert: stamp GOLD 6A29-DC7D-1E10-889D
    void replace(std::size_t place, const T& item) noexcept
    {
        items_[place] = item;
    }

    /// Drops every item.
    // uses-cert: stamp GOLD 72E4-395E-38EE-6D1C
    void clear() noexcept { size_ = 0; }

    /// Copies the items from a place on; returns how many were copied.
    // uses-cert: stamp GOLD ECD0-E07E-98F6-7FA2
    [[nodiscard]] std::size_t copy(
        std::size_t from, std::span<std::optional<T>> out) const noexcept
    {
        const std::size_t left = from < size_ ? size_ - from : 0;
        const std::size_t count = std::min(left, out.size());
        const auto first = std::span(items_).subspan(std::min(from, size_));
        std::ranges::copy(first.first(count), out.begin());
        return count;
    }

private:
    std::array<std::optional<T>, N> items_{};
    std::size_t size_ = 0;
};

}  // namespace radio
