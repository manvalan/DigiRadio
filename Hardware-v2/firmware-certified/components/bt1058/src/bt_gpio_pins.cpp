// uses-cert: stamp-file GOLD F257-B29B-A0FF-1F8F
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

// uses-cert: stamp GOLD EFAC-D4E0-33BF-084D
BtGpioPins::BtGpioPins(platform::IGpioPin& reset, platform::IGpioPin& sysCtrl,
    const IBtAnalogView& analog, const boot::IClock& clock) noexcept
    : reset_(reset), sysCtrl_(sysCtrl), analog_(analog), clock_(clock)
{
}

// uses-cert: stamp GOLD 0E8E-A5B8-EA09-11FD
void BtGpioPins::set(BtPin pin, BtPinMode mode)
{
    if (mode != BtPinMode::Float && supplyIsOff()) {
        ++refusedDrives_;
        apply(pin, BtPinMode::Float);
        return;
    }
    apply(pin, mode);
}

// uses-cert: stamp GOLD 9D17-5D1D-F7E9-4EC4
void BtGpioPins::apply(BtPin pin, BtPinMode mode)
{
    platform::IGpioPin& line = pin == BtPin::Reset ? reset_ : sysCtrl_;
    if (!applyMode(line, mode).has_value()) {
        ++failures_;
    }
}

// uses-cert: stamp GOLD 5961-F1A7-1F0E-8A22
std::uint32_t BtGpioPins::failures() const noexcept { return failures_; }

// uses-cert: stamp GOLD 5558-F789-746C-3024
std::uint32_t BtGpioPins::refusedDrives() const noexcept
{
    return refusedDrives_;
}

// uses-cert: stamp GOLD B58E-C3E6-19A6-22F1
bool BtGpioPins::supplyIsOff() const
{
    return analog_.analog(clock_.nowMs()) == AnalogState::Off;
}

}  // namespace bt1058
