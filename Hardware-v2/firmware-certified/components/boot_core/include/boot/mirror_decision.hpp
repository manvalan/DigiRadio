// uses-cert: stamp-file GOLD 9E37-F31A-F0B0-5D1B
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

/// Whether the joined network is the one the production namespace holds.
enum class JoinedProduction : std::uint8_t { No, Yes };

/// The rule of the copy. The recovery writes a network into the safe
/// namespace too, so a different one is replaced only when the user has
/// saved a production network since the last copy.
// uses-cert: stamp GOLD 00EB-3F1E-7AC4-302C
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

    /// True when a mark of a user save has nothing left to replace: the
    /// proven production network is the one already held. Without this a
    /// later, older production network could replace what the recovery
    /// wrote since. Pure.
    // uses-cert: stamp GOLD A8DB-D59F-A8F2-6FE1
    [[nodiscard]] static constexpr bool clearsMark(
        SafeCopyState held, ProductionNewer newer, JoinedProduction joined,
        LinkProven link) noexcept
    {
        return link == LinkProven::Yes && held == SafeCopyState::Same &&
               newer == ProductionNewer::Yes &&
               joined == JoinedProduction::Yes;
    }
};

}  // namespace boot
