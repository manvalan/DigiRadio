// uses-cert: stamp-file GOLD 82E1-436E-8096-3192
/// @file
/// Commands and replies of the Si4684 over SPI.

#include "radio/si_transport.hpp"

#include <algorithm>

#include "radio/si_read.hpp"

namespace radio {

// uses-cert: stamp GOLD 45E5-066C-C890-C629
SiTransport::SiTransport(platform::ISpiDevice& bus,
                         CtsWaiter& waiter) noexcept
    : bus_(bus), waiter_(waiter)
{
}

// uses-cert: stamp GOLD 3101-6976-D5BB-A0D5
RadioStatus SiTransport::send(const SiCommand& command,
                              core::Delay<core::ms> timeout)
{
    return writeThenWait(command.bytes(), timeout);
}

// uses-cert: stamp GOLD F508-F1D8-3498-6F98
RadioStatus SiTransport::sendBytes(std::span<const std::uint8_t> bytes,
                                   core::Delay<core::ms> timeout)
{
    if (bytes.empty() || bytes.size() > outgoing_.size()) {
        return std::unexpected(RadioError::BadArgument);
    }
    return writeThenWait(bytes, timeout);
}

// uses-cert: stamp GOLD 1544-33E1-4378-48D2
RadioStatus SiTransport::sendHostLoad(
    const SiCommand& header,
    std::span<const std::uint8_t> payload,
    core::Delay<core::ms> timeout)
{
    if (header.bytes().size() != kHostLoadHeaderBytes || payload.empty() ||
        payload.size() > kMaxHostLoadPayload) {
        return std::unexpected(RadioError::BadArgument);
    }
    const auto body =
        std::ranges::copy(header.bytes(), outgoing_.begin()).out;
    const auto end = std::ranges::copy(payload, body).out;
    return writeThenWait({outgoing_.begin(), end}, timeout);
}

// uses-cert: stamp GOLD AEE8-0E3A-1D4C-2E04
RadioStatus SiTransport::writeThenWait(std::span<const std::uint8_t> bytes,
                                       core::Delay<core::ms> timeout)
{
    if (!bus_.transfer(bytes, {})) {
        return std::unexpected(RadioError::Bus);
    }
    return waiter_.wait(timeout);
}

// uses-cert: stamp GOLD EAF0-C2E8-7A3D-8402
RadioResult<SiReply> SiTransport::readReply(std::span<std::uint8_t> buffer)
{
    if (buffer.size() > outgoing_.size()) {
        return std::unexpected(RadioError::BadArgument);
    }
    const auto zeros = std::span(outgoing_).first(buffer.size());
    std::ranges::fill(zeros, std::uint8_t{0});
    return readSiReply(bus_, zeros, buffer);
}

}  // namespace radio
