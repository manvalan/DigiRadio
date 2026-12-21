// uses-cert: stamp-file GOLD 57F4-03EB-50E3-1D31
/// @file
/// Values that the audio_shell tests use, so that no literal other than 0, 1
/// and 2 appears in a test source.
#pragma once

#include <cstddef>
#include <cstdint>

namespace aio_shell_test {

/// ESP_ERR_TIMEOUT as ESP-IDF numbers it.
constexpr std::int32_t kIdfTimeoutCode = 0x107;
/// ESP_FAIL as ESP-IDF numbers it.
constexpr std::int32_t kIdfFailCode = -1;
/// ESP_ERR_INVALID_STATE as ESP-IDF numbers it.
constexpr std::int32_t kIdfInvalidStateCode = 0x103;

}  // namespace aio_shell_test
