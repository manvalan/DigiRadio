// uses-cert: stamp-file GOLD 90C7-4BB3-9026-E612
/// @file
/// A set of channels of the Band III plan.
#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string_view>

#include "radio/dab_channel.hpp"

namespace radio {

/// Channels by their place in the plan, each at most once, lowest first.
/// No allocation: one bit for each channel.
// uses-cert: stamp GOLD E8BE-73E9-2D43-A284
class DabChannelSet {
public:
    /// Adds a channel; nothing changes when it is there already.
    void add(DabChannel channel) noexcept;

    /// How many channels it holds.
    [[nodiscard]] std::size_t count() const noexcept;

    /// Whether it holds the channel.
    [[nodiscard]] bool contains(DabChannel channel) const noexcept;

    /// The channel at a place, the lowest first; empty past the last.
    [[nodiscard]] std::optional<DabChannel> at(
        std::size_t place) const noexcept;

    /// Same channels.
    [[nodiscard]] bool operator==(const DabChannelSet&) const noexcept =
        default;

private:
    std::uint64_t bits_ = 0;
};

/// The channel of the plan with that name, such as "12A"; empty for a
/// name the plan does not have.
[[nodiscard]] std::optional<DabChannel> dabChannelNamed(
    std::string_view name) noexcept;

static_assert(kDabChannelCount <= std::numeric_limits<std::uint64_t>::digits,
              "one bit for each channel of the plan");

}  // namespace radio
