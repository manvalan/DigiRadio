// uses-cert: stamp-file GOLD 2C98-982A-E27B-10DD
/// @file
/// The standby ledger as a touch of the BOOT button sees it.
#pragma once

#include "button/power_toggle.hpp"
#include "compose/standby_ledger.hpp"
#include "svc/source_ports.hpp"

namespace composition {

/// The standby every actor uses, for a touch: held while the app keeps the
/// radio silent, left when the touch asks it to play.
// uses-cert: stamp GOLD DFA3-55D4-604A-A7C5
class StandbyWake final : public button::IStandbyWake {
public:
    /// The ledger must outlive this.
    // uses-cert: stamp GOLD 1C10-1704-1557-16C6
    explicit StandbyWake(compose::StandbyLedger& ledger) noexcept
        : ledger_{ledger}
    {
    }

    /// Whether the app holds the radio in standby.
    // uses-cert: stamp GOLD 1489-E4A5-E968-2AE8
    [[nodiscard]] bool held() const override { return ledger_.held(); }

    /// Leaves the standby through the ledger. A sound held by a cut that did
    /// not finish is said as such; any other refusal is a failure.
    // uses-cert: stamp GOLD E04A-026A-D338-F4F2
    [[nodiscard]] std::expected<void, button::WakeRefusal> wake() override
    {
        const auto left = ledger_.leave();
        if (left) {
            return {};
        }
        return std::unexpected{svc::isHeld(left.error())
                                   ? button::WakeRefusal::SoundHeld
                                   : button::WakeRefusal::Failed};
    }

private:
    compose::StandbyLedger& ledger_;
};

}  // namespace composition
