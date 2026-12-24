// uses-cert: stamp-file GOLD 3C31-5C71-AE45-47B9
/// @file
/// Seam over the ESP-IDF GPIO calls used to read the BOOT button.
#pragma once

#include <cstdint>

#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// Configuration and reading of the GPIO pins of the board.
// uses-cert: stamp GOLD FE00-E8AC-8CD2-849F
class IEspGpioApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspGpioApi() = default;

    /// Configures the pin as an input with the pull-up enabled.
    [[nodiscard]] virtual EspResult<void> configureInputPullUp(
        std::uint8_t pin) = 0;

    /// Level of the pin at the moment of the read: 0 or 1.
    [[nodiscard]] virtual std::uint8_t readLevel(std::uint8_t pin) const = 0;
};

}  // namespace boot_shell
