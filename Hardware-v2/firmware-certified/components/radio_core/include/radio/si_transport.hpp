// uses-cert: stamp-file GOLD 3056-9928-BC75-A9E1
/// @file
/// Commands and replies of the Si4684 over SPI.
#pragma once

#include <array>
#include <cstdint>
#include <span>

#include "platform/spi_device.hpp"
#include "radio/cts_waiter.hpp"
#include "radio/radio_error.hpp"
#include "radio/si_command.hpp"
#include "radio/si_reply.hpp"
#include "radio/transport_constants.hpp"

namespace radio {

/// Sends commands to the chip and returns once it has taken them.
// uses-cert: stamp GOLD 8B1A-7999-4179-6A38
class SiTransport {
public:
    /// Both must outlive the transport; the waiter polls the same chip.
    SiTransport(platform::ISpiDevice& bus, CtsWaiter& waiter) noexcept;

    /// Writes the command, then waits for CTS at most timeoutMs. Slow
    /// commands pass their own limit.
    [[nodiscard]] RadioStatus send(const SiCommand& command,
                                   core::Delay<core::ms> timeout = kCtsTimeout);

    /// Like send, for a command longer than a SiCommand. BadArgument,
    /// without using the bus, when empty or longer than one transfer.
    [[nodiscard]] RadioStatus sendBytes(
        std::span<const std::uint8_t> bytes,
        core::Delay<core::ms> timeout = kCtsTimeout);

    /// Writes the host load header and the firmware piece in one transfer,
    /// then waits for CTS. BadArgument, without using the bus, when header
    /// is not of the host load size or payload is empty or too long.
    [[nodiscard]] RadioStatus sendHostLoad(
        const SiCommand& header,
        std::span<const std::uint8_t> payload,
        core::Delay<core::ms> timeout = kCtsTimeout);

    /// Reads buffer.size() bytes of reply and parses them; the reply
    /// points into buffer. ChipMute when the chip reads all ones,
    /// BadArgument when the buffer is larger than one transfer. Does not
    /// check CTS: ask the reply with accepted().
    [[nodiscard]] RadioResult<SiReply> readReply(
        std::span<std::uint8_t> buffer);

private:
    /// Writes the bytes, then waits for CTS.
    [[nodiscard]] RadioStatus writeThenWait(
        std::span<const std::uint8_t> bytes, core::Delay<core::ms> timeout);

    platform::ISpiDevice& bus_;
    CtsWaiter& waiter_;
    std::array<std::uint8_t, kHostLoadHeaderBytes + kMaxHostLoadPayload>
        outgoing_{};
};

}  // namespace radio
