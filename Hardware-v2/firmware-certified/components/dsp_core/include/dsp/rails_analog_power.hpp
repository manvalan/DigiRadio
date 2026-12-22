// uses-cert: stamp-file GOLD CE0A-494C-37B0-0D78
/// @file
/// Port to the analog supply state, over the board power rails.
#pragma once

#include "dsp/analog_power.hpp"
#include "dsp/dsp_clock.hpp"
#include "platform/power_rails.hpp"

namespace dsp {

/// Reads the rails and never switches them: the reference is const, and the
/// analog supply goes on only on a person's command.
// uses-cert: stamp GOLD 335F-412C-3377-BEB9
class RailsAnalogPower final : public IAnalogPower {
public:
    /// Both must outlive the object.
    RailsAnalogPower(const platform::PowerRails& rails,
                     const IDspClock& clock) noexcept;

    /// True while the supply is on and has had its settle time.
    [[nodiscard]] bool analogOn() const override;

private:
    const platform::PowerRails& rails_;
    const IDspClock& clock_;
};

}  // namespace dsp
