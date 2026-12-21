// uses-cert: stamp-file GOLD AE8C-9AB7-34A9-C0AF
/// @file
/// The control pins of the BT1058 over GPIO.

#include "bt1058/bt_gpio_pins.hpp"

namespace bt1058 {
namespace {

// uses-cert: stamp GOLD E9B1-1179-B027-21E9
platform::PlatformStatus applyMode(platform::IGpioPin& line, BtPinMode mode)
{
    switch (mode) {
        case BtPinMode::Low:
            return line.setOutput(0);
        case BtPinMode::High:
            return line.setOutput(1);
        case BtPinMode::Float:
            break;
    }
    return line.releaseToHighZ();
}

}  // namespace

// uses-cert: stamp GOLD 10A2-AFD9-0E25-480D
BtGpioPins::BtGpioPins(
    platform::IGpioPin& reset, platform::IGpioPin& sysCtrl) noexcept
    : reset_(reset), sysCtrl_(sysCtrl)
{
}

// uses-cert: stamp GOLD 5048-384B-96A9-FC68
void BtGpioPins::set(BtPin pin, BtPinMode mode)
{
    platform::IGpioPin& line = pin == BtPin::Reset ? reset_ : sysCtrl_;
    if (!applyMode(line, mode).has_value()) {
        ++failures_;
    }
}

// uses-cert: stamp GOLD A919-981F-3512-DEDA
std::uint32_t BtGpioPins::failures() const noexcept { return failures_; }

}  // namespace bt1058
