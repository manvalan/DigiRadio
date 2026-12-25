// uses-cert: stamp-file GOLD 8172-B1CF-2FB7-74E9
/// @file
/// Fakes of the whole analog pin list and of the gate over them.
#pragma once

#include <algorithm>
#include <array>

#include "../boot_core/fake_restart_pending.hpp"
#include "fake_gpio_pin.hpp"
#include "listed_pin_source.hpp"
#include "platform/analog_gate.hpp"
#include "platform/board_constants.hpp"
#include "platform/power_rails.hpp"

namespace platform_test {

/// One fake pin for each entry of kAnalogDomainPins, handed out by GPIO by
/// the pin source a gate takes its pins from.
// uses-cert: stamp GOLD 3D4B-86CF-1EB5-EC64
struct FakeAnalogPins {
    /// Binds every entry of the list to its fake.
    // uses-cert: stamp GOLD B6D4-AC26-9A34-564D
    FakeAnalogPins() noexcept
    {
        std::ranges::transform(
            pins, list.begin(), [](FakeGpioPin& pin) { return &pin; });
    }

    /// The fakes, to set failures and read their state.
    std::array<FakeGpioPin, platform::kAnalogDomainPins.size()> pins;
    /// Pointers to the fakes, in the order of kAnalogDomainPins.
    std::array<platform::IGpioPin*, platform::kAnalogDomainPins.size()>
        list{};
    /// The source over the list.
    ListedPinSource source{list};
};

/// The enable line, the power switch and the gate over fake analog pins.
// uses-cert: stamp GOLD DFB5-2C23-6B8B-CB6B
struct FakePowerDomain {
    FakeGpioPin enable;
    platform::PowerRails rails{enable};
    FakeAnalogPins analog;
    /// The pending restart the gate asks; No until a test sets it.
    fakes::FakeRestartPending restart;
    platform::AnalogGate gate{
        rails, platform::AnalogPins::fromSource(analog.source), restart};
};

}  // namespace platform_test
