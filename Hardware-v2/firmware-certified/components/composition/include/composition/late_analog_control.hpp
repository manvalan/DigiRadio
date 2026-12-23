// uses-cert: stamp-file GOLD 3C90-69B9-CADF-3512
/// @file
/// The analog control the routes are built over before the start makes the
/// real one.
#pragma once

#include "power/i_analog_control.hpp"
#include "power/i_analog_preference.hpp"

namespace composition {

/// Stands for the analog control until the start step builds the real one,
/// which needs the outcome of the charger start-up. The routes are built
/// over it with the board. Before attach() nothing powers the domain on:
/// turnOn is NotPowered, as when the charging is not safe; turnOff has
/// nothing to do, since the start keeps the domain off; the state is off,
/// with the stored preference.
// uses-cert: stamp GOLD A005-B195-4A05-0A5A
class LateAnalogControl final : public power::IAnalogControl {
public:
    /// Reads the stored preference for the state before attach(); it must
    /// outlive this control.
    // uses-cert: stamp GOLD 7790-9A17-E1FB-BEC8
    explicit LateAnalogControl(
        const power::IAnalogPreference& preference) noexcept
        : preference_{preference}
    {
    }

    /// Sends every later call to the control; it must outlive this one.
    void attach(power::IAnalogControl& control) noexcept;

    /// The attached control's answer, NotPowered without one.
    [[nodiscard]] platform::PlatformStatus turnOn(
        const platform::ExplicitCommand& command,
        core::Instant<core::ms> now) override;

    /// The attached control's answer; without one the domain is already off.
    [[nodiscard]] platform::PlatformStatus turnOff(
        const platform::ExplicitCommand& command) override;

    /// The attached control's state; without one, off, never refused, with
    /// the stored preference.
    [[nodiscard]] power::AnalogStatus state(
        core::Instant<core::ms> now) const override;

private:
    const power::IAnalogPreference& preference_;
    power::IAnalogControl* control_ = nullptr;
};

}  // namespace composition
