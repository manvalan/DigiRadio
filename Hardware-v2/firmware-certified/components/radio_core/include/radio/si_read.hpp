// uses-cert: stamp-file GOLD 2F64-3C4F-A3AB-FF0C
/// @file
/// One read of the Si4684 over SPI, parsed.
#pragma once

#include <cstdint>
#include <span>

#include "platform/spi_device.hpp"
#include "radio/radio_error.hpp"
#include "radio/si_reply.hpp"

namespace radio {

/// Clocks out zeros and parses what comes back into buffer. The reply
/// points into buffer. A failed transfer is Bus; see SiReply::parse for the
/// other errors, a mute chip among them. zeros must hold only zeros.
[[nodiscard]] RadioResult<SiReply> readSiReply(
    platform::ISpiDevice& bus,
    std::span<const std::uint8_t> zeros,
    std::span<std::uint8_t> buffer);

}  // namespace radio
