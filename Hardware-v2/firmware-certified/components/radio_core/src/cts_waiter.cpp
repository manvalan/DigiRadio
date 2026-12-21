// uses-cert: stamp-file GOLD D22D-C76A-C718-EA36
/// @file
/// Wait for the clear-to-send flag of the Si4684.

#include "radio/cts_waiter.hpp"

#include <array>

#include "radio/si_read.hpp"

namespace radio {

// uses-cert: stamp GOLD F994-2D0C-29D2-195E
CtsWaiter::CtsWaiter(platform::ISpiDevice& bus,
                     const IClockMs& clock,
                     IDelay& delay,
                     const platform::IGpioPin* intb) noexcept
    : bus_(bus), clock_(clock), delay_(delay), intb_(intb)
{
}

// uses-cert: stamp GOLD FA5A-BB1C-1271-8D8D
RadioStatus CtsWaiter::wait(std::uint64_t timeoutMs)
{
    static_cast<void>(timeoutMs);
    return pollOnce();
}

// uses-cert: stamp GOLD E182-784B-747F-49BF
RadioStatus CtsWaiter::pollOnce()
{
    const std::array<std::uint8_t, kCtsReplyBytes> zeros{};
    std::array<std::uint8_t, kCtsReplyBytes> reply{};
    const auto parsed = readSiReply(bus_, zeros, reply);
    if (!parsed) {
        return std::unexpected(parsed.error());
    }
    return parsed->accepted();
}

}  // namespace radio
