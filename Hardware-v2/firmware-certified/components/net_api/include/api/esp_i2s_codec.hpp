// uses-cert: stamp-file GOLD 44D5-FE52-200F-7970
/// @file
/// Bodies of the ESP32 I2S option routes.
#pragma once

#include <expected>
#include <string>
#include <string_view>

#include "api/api_error.hpp"
#include "api/esp_i2s_setting.hpp"

namespace api {

/// Whether a body carries the word that turns the link on.
enum class EspI2sConsent { Given, Missing };

/// Whether the stored value waits for a restart.
enum class RestartNeed { NotNeeded, Needed };

/// The consent of {"confirm":"esp-i2s-on"}; an empty body has none.
/// InvalidJson for a body that cannot be read.
[[nodiscard]] std::expected<EspI2sConsent, ApiError> parseEspI2sConsent(
    std::string_view body);

/// {"applied":…,"origin":…,"stored":…,"restart":…}.
[[nodiscard]] std::string serializeEspI2s(const EspI2sView& view);

/// {"status":"stored","restart":…}.
[[nodiscard]] std::string serializeEspI2sStored(RestartNeed restart);

}  // namespace api
