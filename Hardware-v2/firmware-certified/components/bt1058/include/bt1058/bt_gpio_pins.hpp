// uses-cert: stamp-file GOLD A5E1-CC99-09F1-7BAB
/// @file
/// The control pins of the BT1058 over two GPIO pins of the board.
#pragma once

#include <cstdint>

#include "bt1058/bt_analog_view.hpp"
#include "bt1058/bt_pins.hpp"
#include "core/monotonic_clock.hpp"
#include "platform/gpio_pin.hpp"

namespace bt1058 {

/// Drives RESET and SYS_CTRL through the pins it is given. Building it
/// touches no pin. The analog view is read again right before each level is
/// driven, because whoever asks for the level may have looked before the
/// supply was being cut; only the few microseconds between that read and the
/// write stay open. A pin that fails is counted: IBtPins has no way to
/// return the error, and the call is not repeated.
// uses-cert: stamp GOLD EBE6-91B5-1E11-C385
class BtGpioPins final : public IBtPins {
public:
    /// Takes the RESET pin (kPinBtReset) and the SYS_CTRL pin
    /// (kPinBtSysCtrl), the view of the analog supply and the clock that
    /// tells when to look; all must outlive it. The clock is the one the
    /// analog supply is timed with.
    BtGpioPins(platform::IGpioPin& reset, platform::IGpioPin& sysCtrl,
        const IBtAnalogView& analog,
        const core::IMonotonicClock& clock) noexcept;

    /// Low and High drive the level, unless the analog supply is off: then
    /// the pin is released instead. Float puts the pin in input with no
    /// pull, never drives a level and does not look at the supply.
    void set(BtPin pin, BtPinMode mode) override;

    /// Calls the pins have refused since the start.
    [[nodiscard]] std::uint32_t failures() const noexcept;

    /// Levels not driven since the start because the supply was off.
    [[nodiscard]] std::uint32_t refusedDrives() const noexcept;

private:
    /// Puts the pin in the mode and counts a refused call.
    void apply(BtPin pin, BtPinMode mode);

    /// True when the supply is off now.
    [[nodiscard]] bool supplyIsOff() const;

    platform::IGpioPin& reset_;
    platform::IGpioPin& sysCtrl_;
    const IBtAnalogView& analog_;
    const core::IMonotonicClock& clock_;
    std::uint32_t failures_ = 0;
    std::uint32_t refusedDrives_ = 0;
};

}  // namespace bt1058
