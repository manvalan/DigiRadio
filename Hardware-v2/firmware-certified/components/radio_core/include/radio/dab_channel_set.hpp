// uses-cert: stamp-file GOLD BC66-7309-883D-614F
/// @file
/// A set of channels of the Band III plan.
#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>

#include "radio/dab_channel.hpp"

namespace radio {

/// Channels by their place in the plan, each at most once, lowest first.
/// No allocation: one bit for each channel.
// uses-cert: stamp GOLD 9220-A22A-998D-5FFE
class DabChannelSet {
public:
    /// Adds a channel; nothing changes when it is there already.
    void add(DabChannel channel) noexcept;

    /// How many channels it holds.
    [[nodiscard]] std::size_t count() const noexcept;

    /// The channel at a place, the lowest first; empty past the last.
    [[nodiscard]] std::optional<DabChannel> at(
        std::size_t place) const noexcept;

    /// Same channels.
    [[nodiscard]] bool operator==(const DabChannelSet&) const noexcept =
        default;

private:
    std::uint64_t bits_ = 0;
};

static_assert(kDabChannelCount <= std::numeric_limits<std::uint64_t>::digits,
              "one bit for each channel of the plan");

}  // namespace radio
