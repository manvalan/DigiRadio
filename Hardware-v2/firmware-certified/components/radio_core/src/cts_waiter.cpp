// uses-cert: stamp-file GOLD 0860-3B77-96C5-7A25
/// @file
/// Wait for the clear-to-send flag of the Si4684.

#include "radio/cts_waiter.hpp"

#include <algorithm>
#include <array>

#include "radio/si_read.hpp"

namespace radio {

namespace {

/// True while the outcome of a poll allows another one.
// uses-cert: stamp GOLD 768A-B608-3E01-25D3
bool isPending(const RadioStatus& outcome) noexcept
{
    return !outcome && outcome.error() == RadioError::NotReady;
}

}  // namespace

// uses-cert: stamp GOLD DE26-EA4D-3EE1-8268
CtsWaiter::CtsWaiter(platform::ISpiDevice& bus,
                     const IClockMs& clock,
                     IDelay& delay,
                     const platform::IGpioPin* intb) noexcept
    : bus_(bus), clock_(clock), delay_(delay), intb_(intb)
{
}

// uses-cert: stamp GOLD E6BD-3C7A-FD2E-432B
RadioStatus CtsWaiter::wait(std::uint64_t timeoutMs)
{
    const std::uint64_t deadline = clock_.nowMs() + timeoutMs;
    RadioStatus outcome = pollOnce();
    while (isPending(outcome)) {
        const RadioStatus paused = pauseBeforePoll(deadline);
        if (!paused) {
            return paused;
        }
        outcome = pollOnce();
    }
    return outcome;
}

// uses-cert: stamp GOLD FB51-4567-C83E-CCCF
RadioStatus CtsWaiter::pauseBeforePoll(std::uint64_t deadline)
{
    const std::uint64_t now = clock_.nowMs();
    if (now >= deadline) {
        return std::unexpected(RadioError::Timeout);
    }
    const std::uint64_t pause =
        std::min<std::uint64_t>(kCtsPollPeriodMs, deadline - now);
    delay_.waitMs(static_cast<std::uint32_t>(pause));
    if (clock_.nowMs() > deadline) {
        return std::unexpected(RadioError::Timeout);
    }
    return {};
}

// uses-cert: stamp GOLD D60D-B17C-3B73-BAC3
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
