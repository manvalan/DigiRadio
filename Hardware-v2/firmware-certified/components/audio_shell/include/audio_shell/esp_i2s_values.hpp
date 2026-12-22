// uses-cert: stamp-file GOLD 55E6-82EF-0102-0CE2
/// @file
/// Value types of the I2S seam. No ESP-IDF type appears here.
#pragma once

#include <cstdint>
#include <expected>

#include "audio_shell/esp_i2s_constants.hpp"

namespace aio_shell {

/// Value of an ESP-IDF call, or the code it returned.
template <typename Payload>
using EspResult = std::expected<Payload, EspCode>;

/// One half of the full duplex channel pair.
enum class I2sDirection : std::uint8_t {
    /// Toward the codec.
    Transmit,
    /// From the codec.
    Receive,
};

}  // namespace aio_shell
