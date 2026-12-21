// uses-cert: stamp-file GOLD 8805-C3CE-CF97-070B
/// @file
/// Commands and replies of the Si4684 over SPI.
#pragma once

#include <cstdint>

#include "platform/spi_device.hpp"
#include "radio/cts_waiter.hpp"
#include "radio/radio_error.hpp"
#include "radio/si_command.hpp"
#include "radio/transport_constants.hpp"

namespace radio {

/// Sends commands to the chip and returns once it has taken them.
// uses-cert: stamp GOLD C7C0-FB41-4CAF-C944
class SiTransport {
public:
    /// Both must outlive the transport; the waiter polls the same chip.
    SiTransport(platform::ISpiDevice& bus, CtsWaiter& waiter) noexcept;

    /// Writes the command, then waits for CTS at most timeoutMs. Slow
    /// commands pass their own limit.
    [[nodiscard]] RadioStatus send(const SiCommand& command,
                                   std::uint64_t timeoutMs = kCtsTimeoutMs);

private:
    platform::ISpiDevice& bus_;
    CtsWaiter& waiter_;
};

}  // namespace radio
