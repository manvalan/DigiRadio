// uses-cert: stamp-file GOLD 74EB-E131-5FE6-F2FA
/// @file
/// The declared battery, accepted only on a board whose gauge answered.
#pragma once

#include "platform/explicit_command.hpp"
#include "platform/platform_error.hpp"
#include "power/gauge_at_start.hpp"
#include "power/i_battery_fitment.hpp"

namespace power {

/// Guards a fitment store on a board that may have no gauge: without one
/// nothing watches the charge of the cell, so the battery is not managed.
/// "A battery is fitted" is refused with GaugeAbsent unless the gauge has
/// answered since the boot, and the declaration reads No until it has; the
/// store keeps what the person declared, so a gauge that answers later
/// brings it back. "No battery" passes through.
// uses-cert: stamp GOLD 4E7D-50B7-4F4D-5EA2
class GaugedBatteryFitment final : public IBatteryFitment {
public:
    /// Both must outlive this object.
    // uses-cert: stamp GOLD 1C8C-B628-7784-4E18
    GaugedBatteryFitment(IBatteryFitment& store,
                         const GaugeAtStart& gauge) noexcept
        : store_{store}, gauge_{gauge}
    {
    }

    /// The declaration of the store once the gauge has answered, else No.
    [[nodiscard]] BatteryFitted fitted() const override;

    /// Passes the declaration to the store, unless it is Yes and the gauge
    /// has not answered; then nothing is stored.
    [[nodiscard]] platform::PlatformStatus set(
        const platform::ExplicitCommand& command,
        BatteryFitted fitted) override;

private:
    IBatteryFitment& store_;
    const GaugeAtStart& gauge_;
};

}  // namespace power
