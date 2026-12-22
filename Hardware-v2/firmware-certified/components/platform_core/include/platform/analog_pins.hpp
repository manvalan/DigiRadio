// uses-cert: stamp-file GOLD 1DBC-1C70-A6D1-1181
/// @file
/// The ESP32 pins wired to the analog domain, floated together.
#pragma once

#include <array>

#include "platform/board_constants.hpp"
#include "platform/gpio_pin.hpp"
#include "platform/pin_source.hpp"
#include "platform/platform_error.hpp"

namespace platform {

/// One pin for each entry of kAnalogDomainPins, in that order.
// uses-cert: stamp GOLD EF90-CBE6-D7D1-9BDB
class AnalogPins {
public:
    /// Takes from the source the pin of every GPIO of kAnalogDomainPins, so
    /// that the order holds by construction. The source keeps the ownership
    /// of the pins and outlives the list.
    [[nodiscard]] static AnalogPins fromSource(IPinSource& source) noexcept;

    /// Floats every pin there is, going on past failures. Returns
    /// BadArgument when the source had no pin for an entry, else the first
    /// error.
    [[nodiscard]] PlatformStatus release();

private:
    /// Only fromSource builds a list.
    AnalogPins() = default;

    std::array<IGpioPin*, kAnalogDomainPins.size()> pins_{};
};

}  // namespace platform
