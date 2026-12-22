// uses-cert: stamp-file GOLD 836F-4434-D667-2C62
/// @file
/// Value types of the I2S seam. No ESP-IDF type appears here.
#pragma once

#include <cstdint>
#include <expected>

namespace aio_shell {

/// Result code as ESP-IDF returns it.
using EspCode = std::int32_t;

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
