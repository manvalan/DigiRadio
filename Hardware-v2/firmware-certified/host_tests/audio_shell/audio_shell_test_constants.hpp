// uses-cert: stamp-file GOLD 676C-AD50-C957-5D09
/// @file
/// Values that the audio_shell tests use, so that no literal other than 0, 1
/// and 2 appears in a test source.
#pragma once

#include <cstddef>

#include "audio_shell/esp_i2s_values.hpp"
#include "core/quantity.hpp"

namespace aio_shell_test {

/// ESP_ERR_TIMEOUT as ESP-IDF numbers it.
constexpr aio_shell::EspCode kIdfTimeoutCode{0x107};
/// ESP_FAIL as ESP-IDF numbers it.
constexpr aio_shell::EspCode kIdfFailCode{-1};
/// ESP_ERR_INVALID_STATE as ESP-IDF numbers it.
constexpr aio_shell::EspCode kIdfInvalidStateCode{0x103};

/// Frames in the buffers that the transfer tests pass.
constexpr std::size_t kBufferFrames = 8;
/// Frames that the fake seam reports as moved.
constexpr std::size_t kMovedFrames = 6;
/// Timeout that the transfer tests pass.
constexpr core::Delay<core::ms> kTimeout{25};

}  // namespace aio_shell_test
