// uses-cert: stamp-file GOLD BA9E-FB31-385D-6333
/// @file
/// Result codes of ESP-IDF that the adapters translate. They are repeated
/// here so that the translation builds without ESP-IDF. This file holds
/// values only, so that every number has one name.
#pragma once

#include <cstdint>

namespace platform_shell {

/// The result code of an ESP-IDF call. Any code fits; the named ones are
/// those the adapters tell apart.
enum class EspCode : std::int32_t {
    /// Success (ESP_OK).
    Ok = 0,
    /// Generic failure (ESP_FAIL).
    Fail = -1,
    /// Invalid argument (ESP_ERR_INVALID_ARG).
    InvalidArg = 0x102,
    /// Invalid state (ESP_ERR_INVALID_STATE).
    InvalidState = 0x103,
    /// Requested resource not found (ESP_ERR_NOT_FOUND).
    NotFound = 0x105,
    /// Operation timed out (ESP_ERR_TIMEOUT).
    Timeout = 0x107,
    /// Invalid response (ESP_ERR_INVALID_RESPONSE). The I2C master
    /// transfers return it for a NACK and also for a bus timeout.
    InvalidResponse = 0x108,
};

}  // namespace platform_shell
