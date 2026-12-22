// uses-cert: stamp-file GOLD 8B2C-5CD4-CF51-F7F3
/// @file
/// The pins of the analog domain, built from their list of GPIOs.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

#include "platform/analog_gate.hpp"
#include "platform/board_constants.hpp"
#include "platform/gpio_pin.hpp"

namespace platform {

/// One pin of type Pin for each entry of kAnalogDomainPins, in that order:
/// what AnalogGate takes. A driver asks here for the pin of its GPIO, so it
/// drives the same object the gate floats. Pin is built from a GPIO number.
// uses-cert: stamp GOLD B571-45F5-3FB2-753A
template <class Pin>
class AnalogPinBank {
public:
    /// Builds every pin; no line is touched.
    // uses-cert: stamp GOLD DA1B-E668-6662-839C
    AnalogPinBank() : AnalogPinBank(Indexes{}) {}

    AnalogPinBank(const AnalogPinBank&) = delete;
    AnalogPinBank& operator=(const AnalogPinBank&) = delete;

    /// The list the gate takes; it lives as long as the bank.
    // uses-cert: stamp GOLD 61BA-84A9-192D-6316
    [[nodiscard]] AnalogGate::AnalogPins pins() noexcept { return table_; }

    /// The pin of a GPIO of the analog domain.
    template <std::uint8_t Gpio>
    // uses-cert: stamp GOLD 593A-CE23-77EC-6E0D
    [[nodiscard]] Pin& at() noexcept
    {
        static_assert(containsPin(kAnalogDomainPins, Gpio),
                      "not a pin of the analog domain");
        const auto found = std::ranges::find(kAnalogDomainPins, Gpio);
        return pins_[static_cast<std::size_t>(
            found - kAnalogDomainPins.begin())];
    }

private:
    using Indexes = std::make_index_sequence<kAnalogDomainPins.size()>;

    template <std::size_t... Index>
    // uses-cert: stamp GOLD 06EE-AD65-AB93-0892
    explicit AnalogPinBank(std::index_sequence<Index...>)
        : pins_{Pin(kAnalogDomainPins[Index])...}, table_{&pins_[Index]...}
    {
    }

    std::array<Pin, kAnalogDomainPins.size()> pins_;
    std::array<IGpioPin*, kAnalogDomainPins.size()> table_;
};

}  // namespace platform
