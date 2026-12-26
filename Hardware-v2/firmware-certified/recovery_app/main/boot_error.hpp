// uses-cert: stamp-file GOLD B071-4FBD-696B-8706
/// @file
/// Why the recovery image could not come up, and the reading of ESP-IDF
/// result codes into it.
#pragma once

#include <cstdint>
#include <expected>

#include "esp_err.h"

namespace recovery_app {

/// The step of the start that failed.
enum class BootError : std::uint8_t {
    /// Network interfaces or event loop.
    NetworkStack,
    /// Wi-Fi driver.
    Radio,
    /// mDNS responder.
    Name,
    /// HTTP server.
    Server,
};

/// Outcome of a start step.
using BootResult = std::expected<void, BootError>;

/// Success for ESP_OK, otherwise the step given.
// uses-cert: stamp GOLD 5895-A2FF-4D9E-3C4C
inline BootResult stepOf(esp_err_t code, BootError step)
{
    if (code != ESP_OK) {
        return std::unexpected(step);
    }
    return {};
}

}  // namespace recovery_app
