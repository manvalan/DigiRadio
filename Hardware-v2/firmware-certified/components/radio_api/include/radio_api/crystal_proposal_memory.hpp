// uses-cert: stamp-file GOLD 721C-FABB-68A4-DEEE
/// @file
/// The values the last measure proposed, the only ones that may be stored.
#pragma once

#include <mutex>
#include <optional>

#include "core/power_epoch.hpp"
#include "radio/calibration_command.hpp"
#include "radio/crystal_types.hpp"

namespace radio_api {

/// Keeps one proposal with the power-on it was measured in. Safe from any
/// task. It lives in RAM, so a restart of the board forgets it.
// uses-cert: stamp GOLD 2981-1283-3A43-62BE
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
    // uses-cert: stamp GOLD 9D61-9766-B97D-833A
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
