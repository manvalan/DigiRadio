// uses-cert: stamp-file GOLD 88CE-763F-13AD-ADDE
/// @file
/// Commands and replies of the Si4684 over SPI.

#include "radio/si_transport.hpp"

#include <algorithm>

#include "radio/si_read.hpp"

namespace radio {

// uses-cert: stamp GOLD 8F2A-2E93-EE90-66AA
SiTransport::SiTransport(platform::ISpiDevice& bus,
                         CtsWaiter& waiter) noexcept
    : bus_(bus), waiter_(waiter)
{
}

// uses-cert: stamp GOLD 1E85-8AC0-25AC-6F4E
RadioStatus SiTransport::send(const SiCommand& command,
                              core::Delay<core::ms> timeout)
{
    return writeThenWait(command.bytes(), timeout);
}

// uses-cert: stamp GOLD D200-72E7-10BA-35BC
RadioStatus SiTransport::sendBytes(std::span<const std::uint8_t> bytes,
                                   core::Delay<core::ms> timeout)
{
    if (bytes.empty() || bytes.size() > outgoing_.size()) {
        return std::unexpected(RadioError::BadArgument);
    }
    return writeThenWait(bytes, timeout);
}

// uses-cert: stamp GOLD 4993-3318-6189-C765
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

// uses-cert: stamp GOLD D3AA-57AE-92B0-A933
RadioStatus SiTransport::writeThenWait(std::span<const std::uint8_t> bytes,
                                       core::Delay<core::ms> timeout)
{
    if (!bus_.transfer(bytes, {})) {
        return std::unexpected(RadioError::Bus);
    }
    return waiter_.wait(timeout);
}

// uses-cert: stamp GOLD 4749-90BA-5BCA-F26A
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
