// uses-cert: stamp-file GOLD 386F-CB85-F79D-A0B3
/// @file
/// Commands and replies of the Si4684 over SPI.

#include "radio/si_transport.hpp"

#include <algorithm>

namespace radio {

// uses-cert: stamp GOLD 3819-142D-0BAC-2B50
SiTransport::SiTransport(platform::ISpiDevice& bus,
                         CtsWaiter& waiter) noexcept
    : bus_(bus), waiter_(waiter)
{
}

// uses-cert: stamp GOLD 5579-AB1D-3736-68B9
RadioStatus SiTransport::send(const SiCommand& command,
                              std::uint64_t timeoutMs)
{
    return writeThenWait(command.bytes(), timeoutMs);
}

// uses-cert: stamp GOLD 184B-E3E4-940A-0E84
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

// uses-cert: stamp GOLD 0E93-5881-2018-30A4
RadioStatus SiTransport::writeThenWait(std::span<const std::uint8_t> bytes,
                                       std::uint64_t timeoutMs)
{
    if (!bus_.transfer(bytes, {})) {
        return std::unexpected(RadioError::Bus);
    }
    return waiter_.wait(timeoutMs);
}

}  // namespace radio
