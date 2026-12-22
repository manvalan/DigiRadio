// uses-cert: stamp-file GOLD A08B-CC64-4F27-E612
/// @file
/// Decision to move to a stronger node of the same network.
#pragma once

#include <cstdint>
#include <optional>
#include <span>

#include "boot/roam_types.hpp"
#include "core/point.hpp"
#include "core/quantity.hpp"

namespace boot {

/// What the policy looks at on each reading.
// uses-cert: stamp GOLD ACC0-FE38-7571-9619
struct RoamInput {
    /// The node the station is joined to.
    LinkInfo link;
    /// Nodes of the same network seen by the last scan.
    std::span<const ApCandidate> candidates;
    /// Instant of the reading.
    core::Instant<core::ms> now;
    /// True while a firmware update is being received.
    bool otaActive;
};

/// Pure rule of the roaming: weak signal for several readings, a node that
/// is better by the hysteresis, a pause between moves, never during an update.
// uses-cert: stamp GOLD C634-C4CB-808F-8C01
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
    void countWeak(core::Level<core::dBm> rssi) noexcept;

    /// True when the pause since the last move has passed.
    [[nodiscard]] bool pauseElapsed(core::Instant<core::ms> now) const noexcept;

    /// The strongest node that is better by the hysteresis.
    [[nodiscard]] std::optional<Bssid> bestNode(const RoamInput& input) const;

    std::uint32_t weakReadings_{0};
    /// Instant of the last move; empty until the first one.
    std::optional<core::Instant<core::ms>> lastMove_{};
    std::optional<Bssid> decision_{};
};

}  // namespace boot
