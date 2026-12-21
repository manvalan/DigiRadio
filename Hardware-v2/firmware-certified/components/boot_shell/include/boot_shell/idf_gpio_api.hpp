// uses-cert: stamp-file GOLD DEE6-9DFA-25E6-B1C3
/// @file
/// ESP-IDF implementation of the GPIO seam.
#pragma once

#include <cstdint>

#include "boot_shell/esp_gpio_api.hpp"

namespace boot_shell {

/// Forwards the GPIO calls to ESP-IDF. Compiled for the target only.
// uses-cert: stamp GOLD A546-F3A7-865B-C6CF
class IdfGpioApi final : public IEspGpioApi {
public:
    /// Configures the pin as an input with the pull-up enabled.
    [[nodiscard]] EspResult<void> configureInputPullUp(
        std::uint8_t pin) override;

    /// Level of the pin at the moment of the read: 0 or 1.
    [[nodiscard]] std::uint8_t readLevel(std::uint8_t pin) const override;
};

}  // namespace boot_shell
