// uses-cert: stamp-file GOLD 5775-7C44-CDA4-846F
/// @file
/// Decision to move to a stronger node of the same network.
#pragma once

#include <cstdint>
#include <optional>
#include <span>

#include "boot/roam_types.hpp"

namespace boot {

/// What the policy looks at on each reading.
// uses-cert: stamp GOLD 4D1D-2796-87B3-598D
struct RoamInput {
    /// The node the station is joined to.
    LinkInfo link;
    /// Nodes of the same network seen by the last scan.
    std::span<const ApCandidate> candidates;
    /// Uptime in milliseconds; a wrap of the counter is tolerated.
    std::uint32_t nowMs;
    /// True while a firmware update is being received.
    bool otaActive;
};

/// Pure rule of the roaming: weak signal for several readings, a node that
/// is better by the hysteresis, a pause between moves, never during an update.
// uses-cert: stamp GOLD D06B-4256-A9A4-F4F6
class RoamPolicy {
public:
    /// Starts with no weak reading and no earlier move.
    RoamPolicy() noexcept = default;

    /// Takes one reading and decides whether to move.
    void observe(const RoamInput& input);

    /// The node to move to after the last reading, if any. A query only.
    [[nodiscard]] std::optional<Bssid> decision() const noexcept;

private:
    /// Counts the weak readings in a row.
    void countWeak(std::int8_t rssi) noexcept;

    /// True when the pause since the last move has passed.
    [[nodiscard]] bool pauseElapsed(std::uint32_t nowMs) const noexcept;

    /// The strongest node that is better by the hysteresis.
    [[nodiscard]] std::optional<Bssid> bestNode(const RoamInput& input) const;

    std::uint32_t weakReadings_{0};
    std::uint32_t lastMoveMs_{0};
    bool hasMoved_{false};
    std::optional<Bssid> decision_{};
};

}  // namespace boot
