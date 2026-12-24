// uses-cert: stamp-file GOLD CBF7-72CE-0E16-1836
/// @file
/// Seam over the ESP-IDF call that reports why the chip was reset.
#pragma once

#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// Reads the raw reset cause of the chip. A read changes nothing.
// uses-cert: stamp GOLD 4F9C-64B4-5E29-7732
class IEspResetApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspResetApi() = default;

    /// Raw reset code of the last reset, as the chip numbers it.
    [[nodiscard]] virtual EspCode resetCauseCode() const = 0;
};

}  // namespace boot_shell
