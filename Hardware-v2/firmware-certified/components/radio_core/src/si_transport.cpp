// uses-cert: stamp-file GOLD F362-4436-D594-60F8
/// @file
/// Commands and replies of the Si4684 over SPI.

#include "radio/si_transport.hpp"

namespace radio {

// uses-cert: stamp GOLD B473-57D7-1AB4-1CF2
SiTransport::SiTransport(platform::ISpiDevice& bus,
                         CtsWaiter& waiter) noexcept
    : bus_(bus), waiter_(waiter)
{
}

// uses-cert: stamp GOLD DAAA-4BB7-D02C-CDDA
RadioStatus SiTransport::send(const SiCommand& command,
                              std::uint64_t timeoutMs)
{
    if (!bus_.transfer(command.bytes(), {})) {
        return std::unexpected(RadioError::Bus);
    }
    return waiter_.wait(timeoutMs);
}

}  // namespace radio
