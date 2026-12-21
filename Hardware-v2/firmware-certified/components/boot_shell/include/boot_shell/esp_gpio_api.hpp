// uses-cert: stamp-file GOLD D543-4AD2-EF93-AA52
/// @file
/// Seam over the ESP-IDF GPIO calls used to read the BOOT button.
#pragma once

#include <cstdint>

#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// Configuration and reading of the GPIO pins of the board.
// uses-cert: stamp GOLD 03A2-0FB0-49F4-DA41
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
