// uses-cert: stamp-file GOLD 2B28-D6BA-D684-89FE
/// @file
/// Commands and replies of the Si4684 over SPI.

#include "radio/si_transport.hpp"

#include <algorithm>

#include "radio/si_read.hpp"

namespace radio {

// uses-cert: stamp GOLD D835-6364-F9C2-9036
SiTransport::SiTransport(platform::ISpiDevice& bus,
                         CtsWaiter& waiter) noexcept
    : bus_(bus), waiter_(waiter)
{
}

// uses-cert: stamp GOLD BCF2-922F-5AB2-736D
RadioStatus SiTransport::send(const SiCommand& command,
                              std::uint64_t timeoutMs)
{
    return writeThenWait(command.bytes(), timeoutMs);
}

// uses-cert: stamp GOLD B599-7454-7B67-1EBD
RadioStatus SiTransport::sendBytes(std::span<const std::uint8_t> bytes,
                                   std::uint64_t timeoutMs)
{
    if (bytes.empty() || bytes.size() > outgoing_.size()) {
        return std::unexpected(RadioError::BadArgument);
    }
    return writeThenWait(bytes, timeoutMs);
}

// uses-cert: stamp GOLD CC04-81C7-25F5-15B0
RadioStatus SiTransport::sendHostLoad(
    const SiCommand& header,
    std::span<const std::uint8_t> payload,
    std::uint64_t timeoutMs)
{
    if (header.bytes().size() != kHostLoadHeaderBytes || payload.empty() ||
        payload.size() > kMaxHostLoadPayload) {
        return std::unexpected(RadioError::BadArgument);
    }
    const auto body =
        std::ranges::copy(header.bytes(), outgoing_.begin()).out;
    const auto end = std::ranges::copy(payload, body).out;
    return writeThenWait({outgoing_.begin(), end}, timeoutMs);
}

// uses-cert: stamp GOLD 231A-002D-E9E1-3992
RadioStatus SiTransport::writeThenWait(std::span<const std::uint8_t> bytes,
                                       std::uint64_t timeoutMs)
{
    if (!bus_.transfer(bytes, {})) {
        return std::unexpected(RadioError::Bus);
    }
    return waiter_.wait(timeoutMs);
}

// uses-cert: stamp GOLD C6C5-555C-41C3-3119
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
