// uses-cert: stamp-file GOLD 1F89-8F06-7793-A6C1
/// @file
/// Interface that hands out the GPIO pins of the board by number.
#pragma once

#include "core/gpio_number.hpp"
#include "platform/gpio_pin.hpp"

namespace platform {

/// The pins of the board, looked up by GPIO number.
// uses-cert: stamp GOLD BBF3-EA25-B284-DCFB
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
