// uses-cert: stamp-file GOLD 608E-F5BA-891B-9C85
/// @file
/// The control pins of the BT1058 over two GPIO pins of the board.
#pragma once

#include <cstdint>

#include "bt1058/bt_pins.hpp"
#include "platform/gpio_pin.hpp"

namespace bt1058 {

/// Drives RESET and SYS_CTRL through the pins it is given. Building it
/// touches no pin. A pin that fails is counted: IBtPins has no way to
/// return the error, and the call is not repeated.
// uses-cert: stamp GOLD 1181-A942-A350-AE5E
class BtGpioPins final : public IBtPins {
public:
    /// Takes the RESET pin (kPinBtReset) and the SYS_CTRL pin
    /// (kPinBtSysCtrl), which must outlive it.
    BtGpioPins(platform::IGpioPin& reset, platform::IGpioPin& sysCtrl) noexcept;

    /// Low and High drive the level; Float puts the pin in input with no
    /// pull and never drives a level.
    void set(BtPin pin, BtPinMode mode) override;

    /// Calls the pins have refused since the start.
    [[nodiscard]] std::uint32_t failures() const noexcept;

private:
    platform::IGpioPin& reset_;
    platform::IGpioPin& sysCtrl_;
    std::uint32_t failures_ = 0;
};

}  // namespace bt1058
