// uses-cert: stamp-file GOLD F5BB-1A25-B913-E5A3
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

// uses-cert: stamp GOLD 6C81-F731-DC3F-D059
BtGpioPins::BtGpioPins(platform::IGpioPin& reset, platform::IGpioPin& sysCtrl,
    const IBtAnalogView& analog,
    const core::IMonotonicClock& clock) noexcept
    : reset_(reset), sysCtrl_(sysCtrl), analog_(analog), clock_(clock)
{
}

// uses-cert: stamp GOLD 5C83-52BA-1584-2915
void BtGpioPins::set(BtPin pin, BtPinMode mode)
{
    if (mode != BtPinMode::Float && supplyIsOff()) {
        ++refusedDrives_;
        apply(pin, BtPinMode::Float);
        return;
    }
    apply(pin, mode);
}

// uses-cert: stamp GOLD 25CD-70AE-0A13-D4B2
void BtGpioPins::apply(BtPin pin, BtPinMode mode)
{
    platform::IGpioPin& line = pin == BtPin::Reset ? reset_ : sysCtrl_;
    if (!applyMode(line, mode).has_value()) {
        ++failures_;
    }
}

// uses-cert: stamp GOLD 035E-5FF4-1CB9-BEE2
std::uint32_t BtGpioPins::failures() const noexcept { return failures_; }

// uses-cert: stamp GOLD 11FE-5B83-52B7-37C0
std::uint32_t BtGpioPins::refusedDrives() const noexcept
{
    return refusedDrives_;
}

// uses-cert: stamp GOLD 88B6-1573-A599-2B10
bool BtGpioPins::supplyIsOff() const
{
    // The view takes the wrapping 32-bit count of the analog gate.
    const auto nowMs =
        static_cast<std::uint32_t>(clock_.now().fromOrigin().value());
    return analog_.analog(nowMs) == AnalogState::Off;
}

}  // namespace bt1058
