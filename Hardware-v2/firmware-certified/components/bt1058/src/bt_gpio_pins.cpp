// uses-cert: stamp-file GOLD 19E9-B92F-DBAF-EFC9
/// @file
/// The control pins of the BT1058 over GPIO.

#include "bt1058/bt_gpio_pins.hpp"

namespace bt1058 {
namespace {

// uses-cert: stamp GOLD 652A-3A64-FB51-802B
platform::PlatformStatus applyMode(platform::IGpioPin& line, BtPinMode mode)
{
    switch (mode) {
        case BtPinMode::Low:
            return line.setOutput(core::PinLevel::Low);
        case BtPinMode::High:
            return line.setOutput(core::PinLevel::High);
        case BtPinMode::Float:
            break;
    }
    return line.releaseToHighZ();
}

}  // namespace

// uses-cert: stamp GOLD 1166-1FA4-6DE9-AAE6
BtGpioPins::BtGpioPins(platform::IGpioPin& reset, platform::IGpioPin& sysCtrl,
    const IBtAnalogView& analog,
    const core::IMonotonicClock& clock) noexcept
    : reset_(reset), sysCtrl_(sysCtrl), analog_(analog), clock_(clock)
{
}

// uses-cert: stamp GOLD 6800-DF43-C303-EC27
void BtGpioPins::set(BtPin pin, BtPinMode mode)
{
    if (mode != BtPinMode::Float && supplyIsOff()) {
        ++refusedDrives_;
        apply(pin, BtPinMode::Float);
        return;
    }
    apply(pin, mode);
}

// uses-cert: stamp GOLD DC58-80D8-4554-DD93
void BtGpioPins::apply(BtPin pin, BtPinMode mode)
{
    platform::IGpioPin& line = pin == BtPin::Reset ? reset_ : sysCtrl_;
    if (!applyMode(line, mode).has_value()) {
        ++failures_;
    }
}

// uses-cert: stamp GOLD 88E4-AFD7-C7E1-3D30
std::uint32_t BtGpioPins::failures() const noexcept { return failures_; }

// uses-cert: stamp GOLD CD29-1F2B-5214-3765
std::uint32_t BtGpioPins::refusedDrives() const noexcept
{
    return refusedDrives_;
}

// uses-cert: stamp GOLD 251E-FCA3-7A8D-62B9
bool BtGpioPins::supplyIsOff() const
{
    return analog_.analog(clock_.now()) == AnalogState::Off;
}

}  // namespace bt1058
