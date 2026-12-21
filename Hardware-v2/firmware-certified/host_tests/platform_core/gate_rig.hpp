// uses-cert: stamp-file GOLD 6B22-F4FD-C777-6407
/// @file
/// Fakes of the whole analog pin list and of the gate over them.
#pragma once

#include <algorithm>
#include <array>

#include "fake_gpio_pin.hpp"
#include "platform/analog_gate.hpp"
#include "platform/board_constants.hpp"
#include "platform/power_rails.hpp"

namespace platform_test {

/// One fake pin for each entry of kAnalogDomainPins, and the list of them
/// that a gate takes: list[i] is the pin of GPIO kAnalogDomainPins[i].
// uses-cert: stamp GOLD CC5E-CAB1-686E-969F
struct FakeAnalogPins {
    /// Binds every entry of the list to its fake.
    // uses-cert: stamp GOLD 0CA6-0977-4913-D391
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
};

/// The enable line, the power switch and the gate over fake analog pins.
// uses-cert: stamp GOLD 9E48-AF4A-DDBF-9A2A
struct FakePowerDomain {
    FakeGpioPin enable;
    platform::PowerRails rails{enable};
    FakeAnalogPins analog;
    platform::AnalogGate gate{rails, analog.list};
};

}  // namespace platform_test
