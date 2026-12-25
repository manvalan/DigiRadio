// uses-cert: stamp-file GOLD 33D6-B3F7-0160-D25E
/// @file
/// Whether the joined network may replace what the safe namespace holds.
#pragma once

#include <cstdint>

#include "boot/production_newer_mark.hpp"

namespace boot {

/// What the safe namespace holds, against the joined network.
enum class SafeCopyState : std::uint8_t { Missing, Same, Different };

/// Whether the joined network has held the link for the settle time.
enum class LinkProven : std::uint8_t { No, Yes };

/// The rule of the copy. The recovery writes a network into the safe
/// namespace too, so a different one is replaced only when the user has
/// saved a production network since the last copy.
// uses-cert: stamp GOLD 9524-CD53-3D95-A05F
struct MirrorDecision {
    /// True only for a proven link, when nothing is held, or when another
    /// network is held and the production one is newer. Pure.
    // uses-cert: stamp GOLD CA88-01CB-4761-0124
    [[nodiscard]] static constexpr bool shouldCopy(
        SafeCopyState held, ProductionNewer newer, LinkProven link) noexcept
    {
        const bool replaceable =
            held == SafeCopyState::Missing ||
            (held == SafeCopyState::Different &&
             newer == ProductionNewer::Yes);
        return link == LinkProven::Yes && replaceable;
    }
};

}  // namespace boot
