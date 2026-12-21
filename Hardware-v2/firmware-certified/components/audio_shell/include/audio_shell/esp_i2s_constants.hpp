// uses-cert: stamp-file GOLD D5D5-C4A5-7F25-D600
/// @file
/// Result codes of the ESP-IDF I2S calls that the audio shell depends on.
/// This file holds values only, so that every number has one name.
#pragma once

#include <cstdint>

namespace aio_shell {

/// Result code of a successful ESP-IDF call (ESP_OK).
constexpr std::int32_t kEspOk = 0;

/// Result code of an ESP-IDF call that waited too long (ESP_ERR_TIMEOUT).
constexpr std::int32_t kEspErrTimeout = 0x107;

}  // namespace aio_shell
