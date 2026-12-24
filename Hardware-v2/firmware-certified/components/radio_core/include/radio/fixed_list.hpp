// uses-cert: stamp-file GOLD 7360-D482-AC7E-8178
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
// uses-cert: stamp GOLD 025F-8B87-7714-78A5
template <typename T, std::size_t N>
class FixedList {
public:
    /// Adds an item; Incomplete, and the item dropped, when full.
    // uses-cert: stamp GOLD 2550-C0EA-9DA1-1C32
    [[nodiscard]] ListStatus append(const T& item) noexcept
    {
        if (size_ == N) {
            return ScanCompleteness::Incomplete;
        }
        items_[size_++] = item;
        return ScanCompleteness::Complete;
    }

    /// Items held.
    // uses-cert: stamp GOLD B27F-327E-CCC0-6DDF
    [[nodiscard]] std::size_t size() const noexcept { return size_; }

    /// The item at a place below size().
    // uses-cert: stamp GOLD 9179-93D1-ED1B-AED4
    [[nodiscard]] const T& at(std::size_t place) const noexcept
    {
        return *items_[place];
    }

    /// Replaces the item at a place below size().
    // uses-cert: stamp GOLD 8525-9F68-8283-46EF
    void replace(std::size_t place, const T& item) noexcept
    {
        items_[place] = item;
    }

    /// Drops every item.
    // uses-cert: stamp GOLD DD74-CA40-A59B-5251
    void clear() noexcept { size_ = 0; }

    /// Copies the items from a place on; returns how many were copied.
    // uses-cert: stamp GOLD B03A-A567-75BF-9C55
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
