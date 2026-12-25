// uses-cert: stamp-file GOLD 6DB9-5958-C6A7-2780
/// @file
/// The edge interrupt of a pin over ESP-IDF.
#pragma once

#include "boot_shell/esp_gpio_isr_api.hpp"

namespace boot_shell {

/// Puts an IRAM interrupt on a pin. The ring it writes is taken from the
/// internal RAM, which the interrupt reaches while the flash is written; it
/// is kept for the whole run.
// uses-cert: stamp GOLD 404C-AFB6-A667-11B1
class IdfGpioIsrApi final : public IEspGpioIsrApi {
public:
    /// The ring of the pin, or the code of the call that failed. Call it
    /// until it succeeds, then no more.
    [[nodiscard]] EspResult<button::EdgeRing*> watchBothEdges(
        std::uint8_t pin) override;
};

}  // namespace boot_shell
