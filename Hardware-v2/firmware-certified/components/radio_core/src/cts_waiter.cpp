// uses-cert: stamp-file GOLD 0B67-1073-25C0-4165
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

// uses-cert: stamp GOLD 12AA-F8FC-B398-29FA
CtsWaiter::CtsWaiter(platform::ISpiDevice& bus,
                     const core::IMonotonicClock& clock,
                     IDelay& delay,
                     const platform::IGpioPin* intb) noexcept
    : bus_(bus), clock_(clock), delay_(delay), intb_(intb)
{
}

// uses-cert: stamp GOLD 4AE0-3FA3-6585-B512
RadioStatus CtsWaiter::wait(core::Delay<core::ms> timeout)
{
    const core::Instant<core::ms> deadline = clock_.now() + timeout;
    shortcutTaken_ = false;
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

// uses-cert: stamp GOLD 0114-A496-C8A6-6C84
RadioStatus CtsWaiter::pauseBeforePoll(core::Instant<core::ms> deadline)
{
    const core::Instant<core::ms> now = clock_.now();
    if (now >= deadline) {
        return std::unexpected(RadioError::Timeout);
    }
    shortcutTaken_ = !shortcutTaken_ && isIntbAsserted();
    if (!shortcutTaken_) {
        delay_.wait(std::min(kCtsPollPeriod, deadline - now));
    }
    if (clock_.now() > deadline) {
        return std::unexpected(RadioError::Timeout);
    }
    return {};
}

// uses-cert: stamp GOLD 5EB8-77CF-2EBA-0580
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

// uses-cert: stamp GOLD 974A-DADB-688D-4B69
bool CtsWaiter::isIntbAsserted() const
{
    if (intb_ == nullptr) {
        return false;
    }
    const auto level = intb_->readLevel();
    return level && *level == kIntbActiveLevel;
}

}  // namespace radio
