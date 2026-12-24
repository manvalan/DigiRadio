// uses-cert: stamp-file GOLD 8EDB-7839-FD92-8115
/// @file
/// The words of the ESP32 I2S option routes.
#pragma once

#include <string_view>

namespace api {

/// Word a person sends to turn the link on.
constexpr std::string_view kEspI2sOnWord = "esp-i2s-on";

/// Stored value that was never written.
constexpr std::string_view kStoredAbsent = "absent";

/// Stored value that cannot be read.
constexpr std::string_view kStoredUnreadable = "unreadable";

/// The stored value differs from the one in use.
constexpr std::string_view kRestartNeeded = "needed";

/// The stored value is the one in use.
constexpr std::string_view kRestartNotNeeded = "not_needed";

}  // namespace api
