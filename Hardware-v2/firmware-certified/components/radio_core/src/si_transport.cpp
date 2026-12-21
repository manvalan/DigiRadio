// uses-cert: stamp-file GOLD 20CD-131D-BBA5-C500
/// @file
/// Commands and replies of the Si4684 over SPI.

#include "radio/si_transport.hpp"

#include <algorithm>

#include "radio/si_read.hpp"

namespace radio {

// uses-cert: stamp GOLD C77A-CC5E-ABB3-8241
SiTransport::SiTransport(platform::ISpiDevice& bus,
                         CtsWaiter& waiter) noexcept
    : bus_(bus), waiter_(waiter)
{
}

// uses-cert: stamp GOLD 265B-FCD1-4724-F12D
RadioStatus SiTransport::send(const SiCommand& command,
                              std::uint64_t timeoutMs)
{
    return writeThenWait(command.bytes(), timeoutMs);
}

// uses-cert: stamp GOLD 193F-C658-9636-6EF6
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

// uses-cert: stamp GOLD F638-D0D2-9C11-287C
RadioStatus SiTransport::writeThenWait(std::span<const std::uint8_t> bytes,
                                       std::uint64_t timeoutMs)
{
    if (!bus_.transfer(bytes, {})) {
        return std::unexpected(RadioError::Bus);
    }
    return waiter_.wait(timeoutMs);
}

// uses-cert: stamp GOLD 53D0-4C47-CAA2-86F5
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
