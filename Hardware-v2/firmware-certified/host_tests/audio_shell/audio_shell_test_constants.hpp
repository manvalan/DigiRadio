// uses-cert: stamp-file GOLD 6F24-464F-C17F-B2C9
/// @file
/// Values that the audio_shell tests use, so that no literal other than 0, 1
/// and 2 appears in a test source.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace aio_shell_test {

/// ESP_ERR_TIMEOUT as ESP-IDF numbers it.
constexpr std::int32_t kIdfTimeoutCode = 0x107;
/// ESP_FAIL as ESP-IDF numbers it.
constexpr std::int32_t kIdfFailCode = -1;
/// ESP_ERR_INVALID_STATE as ESP-IDF numbers it.
constexpr std::int32_t kIdfInvalidStateCode = 0x103;

/// Samples in the buffers that the transfer tests pass.
constexpr std::size_t kBufferSamples = 8;
/// Samples that the fake seam reports as moved.
constexpr std::size_t kMovedSamples = 6;
/// Timeout that the transfer tests pass.
constexpr core::Delay<core::ms> kTimeout{25};

}  // namespace aio_shell_test
