// uses-cert: stamp-file GOLD 0D14-378A-BFEE-197E
/// @file
/// Interface that hands out the GPIO pins of the board by number.
#pragma once

#include <cstdint>

#include "platform/gpio_pin.hpp"

namespace platform {

/// The pins of the board, looked up by GPIO number.
// uses-cert: stamp GOLD 3457-0092-7142-320C
class IPinSource {
public:
    /// Lets the concrete source release its resources.
    virtual ~IPinSource() = default;

    /// The pin of the GPIO, or nullptr when the source has none. The source
    /// keeps the ownership.
    [[nodiscard]] virtual IGpioPin* pin(std::uint8_t gpio) = 0;

protected:
    /// Only concrete sources are built; copying one would share its pins.
    IPinSource() = default;
    IPinSource(const IPinSource&) = delete;
    IPinSource& operator=(const IPinSource&) = delete;
};

}  // namespace platform
