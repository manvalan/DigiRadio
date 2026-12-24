// uses-cert: stamp-file GOLD F927-B070-88DF-2C64
/// @file
/// Interface that hands out the GPIO pins of the board by number.
#pragma once

#include "core/gpio_number.hpp"
#include "platform/gpio_pin.hpp"

namespace platform {

/// The pins of the board, looked up by GPIO number.
// uses-cert: stamp GOLD 71A5-0149-22DC-2FCA
class IPinSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IPinSource() = default;

    /// The pin of the GPIO, or nullptr when the source has none. The source
    /// keeps the ownership.
    [[nodiscard]] virtual IGpioPin* pin(core::GpioNumber gpio) = 0;

protected:
    /// Only concrete sources are built; copying one would share its pins.
    IPinSource() = default;
    IPinSource(const IPinSource&) = delete;
    IPinSource& operator=(const IPinSource&) = delete;
};

}  // namespace platform
