// uses-cert: stamp-file GOLD B597-0359-E3F5-795E
/// @file
/// Reading of the reply bytes of the Si4684: status flags and payload.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "radio/radio_constants.hpp"
#include "radio/radio_error.hpp"

namespace radio {

/// A reply read from the chip. It points into the buffer it was parsed
/// from: keep that buffer while the reply is in use.
// uses-cert: stamp GOLD 8C4D-9F37-A554-A516
class SiReply {
public:
    /// Splits the raw bytes read over SPI: the lead-in byte, STATUS0 to
    /// STATUS3, then the payload. Refuses a reply shorter than the status
    /// and a chip that reads all ones (ChipMute).
    [[nodiscard]] static RadioResult<SiReply> parse(
        std::span<const std::uint8_t> raw) noexcept;

    /// STATUS0 to STATUS3.
    [[nodiscard]] const std::array<std::uint8_t, kStatusBytes>& status()
        const noexcept;

    /// Bytes after the four status bytes.
    [[nodiscard]] std::span<const std::uint8_t> payload() const noexcept;

    /// Ok when the chip is ready and accepted the command; NotReady when
    /// CTS is low, CommandRejected when ERR_CMD is set.
    [[nodiscard]] RadioStatus accepted() const noexcept;

private:
    SiReply(const std::array<std::uint8_t, kStatusBytes>& status,
            std::span<const std::uint8_t> payload) noexcept;

    std::array<std::uint8_t, kStatusBytes> status_;
    std::span<const std::uint8_t> payload_;
};

}  // namespace radio
