// uses-cert: stamp-file GOLD 5742-C67A-B59A-93EF
/// @file
/// Result codes of the ESP-IDF I2S calls that the audio shell depends on.
/// This file holds values only, so that every number has one name.
#pragma once

#include <cstdint>

namespace aio_shell {

/// Result code as ESP-IDF returns it. Any other value of the underlying
/// type is a failure that the shell does not tell apart.
enum class EspCode : std::int32_t {
    /// The call succeeded (ESP_OK).
    Ok = 0,
    /// The call waited too long (ESP_ERR_TIMEOUT).
    Timeout = 0x107,
};

}  // namespace aio_shell
