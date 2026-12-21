// uses-cert: stamp-file GOLD 1253-239E-5F18-3CF7
/// @file
/// Seam over the ESP-IDF call that reports why the chip was reset.
#pragma once

#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// Reads the raw reset cause of the chip. A read changes nothing.
// uses-cert: stamp GOLD CE7B-039B-1EBD-5552
class IEspResetApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspResetApi() = default;

    /// Raw reset code of the last reset, as the chip numbers it.
    [[nodiscard]] virtual EspCode resetCauseCode() const = 0;
};

}  // namespace boot_shell
