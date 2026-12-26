// uses-cert: stamp-file GOLD 0642-0EC1-4F5A-35DA
/// @file
/// Reason codes of the driver, as in wifi_err_reason_t of ESP-IDF. The
/// target build checks them against the driver's own names.
#pragma once

#include <cstdint>

namespace boot {

/// WIFI_REASON_MIC_FAILURE.
constexpr std::uint8_t kReasonMicFailure = 14;

/// WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT.
constexpr std::uint8_t kReasonFourWayTimeout = 15;

/// WIFI_REASON_NO_AP_FOUND.
constexpr std::uint8_t kReasonNoApFound = 201;

/// WIFI_REASON_AUTH_FAIL.
constexpr std::uint8_t kReasonAuthFail = 202;

/// WIFI_REASON_HANDSHAKE_TIMEOUT.
constexpr std::uint8_t kReasonHandshakeTimeout = 204;

}  // namespace boot
