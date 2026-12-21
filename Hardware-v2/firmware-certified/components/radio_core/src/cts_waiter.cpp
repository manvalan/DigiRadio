// uses-cert: stamp-file GOLD 7A0F-2525-0A35-69A3
/// @file
/// Wait for the clear-to-send flag of the Si4684.

#include "radio/cts_waiter.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

#include "radio/si_read.hpp"

namespace radio {

namespace {

/// Watches the outcomes of the polls and says when to stop.
// uses-cert: stamp GOLD 4733-9E9A-5277-336F
class PollWatch {
public:
    /// Takes note of one more outcome.
    // uses-cert: stamp GOLD D4F4-B0D5-01FD-A556
    void record(const RadioStatus& outcome) noexcept
    {
        const bool mute = isError(outcome, RadioError::ChipMute);
        muteReads_ = mute ? muteReads_ + 1 : 0;
    }

    /// True while this outcome allows another poll: the chip is busy, or
    /// mute for fewer reads in a row than the limit.
    // uses-cert: stamp GOLD 64A4-E484-75B1-5A4F
    [[nodiscard]] bool isPending(const RadioStatus& outcome) const noexcept
    {
        if (isError(outcome, RadioError::ChipMute)) {
            return muteReads_ < kMuteReadsLimit;
        }
        return isError(outcome, RadioError::NotReady);
    }

private:
    /// True when the outcome is this error.
    // uses-cert: stamp GOLD C6D9-1BD1-130E-22ED
    [[nodiscard]] static bool isError(const RadioStatus& outcome,
                                      RadioError error) noexcept
    {
        return !outcome && outcome.error() == error;
    }

    std::size_t muteReads_ = 0;
};

}  // namespace

// uses-cert: stamp GOLD FA4A-DA08-7CF4-466F
CtsWaiter::CtsWaiter(platform::ISpiDevice& bus,
                     const IClockMs& clock,
                     IDelay& delay,
                     const platform::IGpioPin* intb) noexcept
    : bus_(bus), clock_(clock), delay_(delay), intb_(intb)
{
}

// uses-cert: stamp GOLD 9752-9EA0-0428-D478
RadioStatus CtsWaiter::wait(std::uint64_t timeoutMs)
{
    const std::uint64_t deadline = clock_.nowMs() + timeoutMs;
    PollWatch watch;
    RadioStatus outcome = pollOnce();
    watch.record(outcome);
    while (watch.isPending(outcome)) {
        const RadioStatus paused = pauseBeforePoll(deadline);
        if (!paused) {
            return paused;
        }
        outcome = pollOnce();
        watch.record(outcome);
    }
    return outcome;
}

// uses-cert: stamp GOLD 982B-BA18-92EA-6287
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

// uses-cert: stamp GOLD CC49-3120-D594-CD36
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
