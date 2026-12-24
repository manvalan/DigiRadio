// uses-cert: stamp-file GOLD AD2D-15FB-F9ED-DFB0
/// @file
/// The pins of the analog domain, built from their list of GPIOs.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

#include "core/gpio_number.hpp"
#include "platform/analog_gate.hpp"
#include "platform/analog_pins.hpp"
#include "platform/board_constants.hpp"
#include "platform/gpio_pin.hpp"
#include "platform/pin_source.hpp"

namespace platform {

/// One pin of type Pin for each entry of kAnalogDomainPins, in that order:
/// what AnalogGate takes. A driver asks here for the pin of its GPIO, so it
/// drives the same object the gate floats. Pin is built from a GPIO number.
// uses-cert: stamp GOLD 0285-5E44-8399-7449
template <class Pin>
class AnalogPinBank final : public IPinSource {
public:
    /// Builds every pin; no line is touched.
    // uses-cert: stamp GOLD 1263-336B-813E-D15F
    AnalogPinBank() : AnalogPinBank(Indexes{}) {}

    /// The list the gate takes; it lives as long as the bank.
    // uses-cert: stamp GOLD B9A2-6730-72E4-40CF
    [[nodiscard]] AnalogPins pins() noexcept
    {
        return AnalogPins::fromSource(*this);
    }

    /// The pin of the GPIO, or nullptr outside the analog domain.
    // uses-cert: stamp GOLD 1598-24C3-DB0C-0B97
    [[nodiscard]] IGpioPin* pin(core::GpioNumber gpio) override
    {
        const auto found = std::ranges::find(kAnalogDomainPins, gpio);
        return found == kAnalogDomainPins.end()
            ? nullptr
            : &pins_[static_cast<std::size_t>(
                  found - kAnalogDomainPins.begin())];
    }

    /// The pin of a GPIO of the analog domain.
    template <std::uint8_t Gpio>
    // uses-cert: stamp GOLD 5DE6-3245-A96F-CD18
    [[nodiscard]] Pin& at() noexcept
    {
        constexpr auto kWanted = core::GpioNumber::fixed(Gpio);
        static_assert(containsPin(kAnalogDomainPins, kWanted),
                      "not a pin of the analog domain");
        const auto found = std::ranges::find(kAnalogDomainPins, kWanted);
        return pins_[static_cast<std::size_t>(
            found - kAnalogDomainPins.begin())];
    }

private:
    using Indexes = std::make_index_sequence<kAnalogDomainPins.size()>;

    template <std::size_t... Index>
    // uses-cert: stamp GOLD 3414-CB11-0149-8B68
    explicit AnalogPinBank(std::index_sequence<Index...>)
        : pins_{Pin(kAnalogDomainPins[Index])...}
    {
    }

    std::array<Pin, kAnalogDomainPins.size()> pins_;
};

}  // namespace platform
