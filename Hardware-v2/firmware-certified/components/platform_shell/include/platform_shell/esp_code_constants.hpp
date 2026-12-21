// uses-cert: stamp-file GOLD 62B9-2009-5102-BE57
/// @file
/// Result codes of ESP-IDF that the adapters translate. They are repeated
/// here so that the translation builds without ESP-IDF. This file holds
/// values only, so that every number has one name.
#pragma once

namespace platform_shell {

/// Success (ESP_OK).
constexpr int kEspCodeOk = 0;
/// Generic failure (ESP_FAIL).
constexpr int kEspCodeFail = -1;
/// Invalid argument (ESP_ERR_INVALID_ARG).
constexpr int kEspCodeInvalidArg = 0x102;
/// Invalid state (ESP_ERR_INVALID_STATE).
constexpr int kEspCodeInvalidState = 0x103;
/// Requested resource not found (ESP_ERR_NOT_FOUND).
constexpr int kEspCodeNotFound = 0x105;
/// Operation timed out (ESP_ERR_TIMEOUT).
constexpr int kEspCodeTimeout = 0x107;
/// Invalid response (ESP_ERR_INVALID_RESPONSE). The I2C master transfers
/// return it for a NACK and also for a bus timeout.
constexpr int kEspCodeInvalidResponse = 0x108;

}  // namespace platform_shell
