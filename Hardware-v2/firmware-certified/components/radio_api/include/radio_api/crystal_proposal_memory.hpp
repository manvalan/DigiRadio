// uses-cert: stamp-file GOLD 8EAC-284F-E852-AADC
/// @file
/// The values the last measure proposed, the only ones that may be stored.
#pragma once

#include <mutex>
#include <optional>

#include "core/power_epoch.hpp"
#include "radio/calibration_command.hpp"
#include "radio/crystal_types.hpp"

namespace radio_api {

/// Whether the request gives all three values and they are these.
[[nodiscard]] bool asksExactly(const radio::command::ApplyCrystal& asked,
                               const radio::PowerUpParams& values) noexcept;

/// Keeps one proposal with the power-on it was measured in. Safe from any
/// task. It lives in RAM, so a restart of the board forgets it.
// uses-cert: stamp GOLD C5E8-C4F9-1DE6-9202
class CrystalProposalMemory {
public:
    /// Keeps the values measured during this power-on.
    void keep(const radio::PowerUpParams& proposed, core::PowerEpoch measured);

    /// Forgets the proposal.
    void forget();

    /// True when all three values are given, are those kept and the analog
    /// side was not powered again since they were measured.
    [[nodiscard]] bool confirms(const radio::command::ApplyCrystal& asked,
                                core::PowerEpoch now) const;

private:
    /// A proposal and its power-on.
    // uses-cert: stamp GOLD B147-51C9-D235-43C5
    struct Proposal {
        /// The values.
        radio::PowerUpParams values;
        /// When they were measured.
        core::PowerEpoch measured;
    };

    mutable std::mutex mutex_;
    std::optional<Proposal> kept_;
};

}  // namespace radio_api
