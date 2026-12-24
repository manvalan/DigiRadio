// uses-cert: stamp-file GOLD 67F5-8DFB-9B07-B665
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
// uses-cert: stamp GOLD 5862-50A1-4D3C-278E
class PollWatch {
public:
    /// Takes note of one more outcome.
    // uses-cert: stamp GOLD D84B-A931-E088-C2C5
    void record(const RadioStatus& outcome) noexcept
    {
        const bool mute = isError(outcome, RadioError::ChipMute);
        muteReads_ = mute ? muteReads_ + 1 : 0;
    }

    /// True while this outcome allows another poll: the chip is busy, or
    /// mute for fewer reads in a row than the limit.
    // uses-cert: stamp GOLD 475A-A77B-AA0A-A0B5
    [[nodiscard]] bool isPending(const RadioStatus& outcome) const noexcept
    {
        if (isError(outcome, RadioError::ChipMute)) {
            return muteReads_ < kMuteReadsLimit;
        }
        return isError(outcome, RadioError::NotReady);
    }

private:
    /// True when the outcome is this error.
    // uses-cert: stamp GOLD 3506-32E3-C1EA-9F19
    [[nodiscard]] static bool isError(const RadioStatus& outcome,
                                      RadioError error) noexcept
    {
        return !outcome && outcome.error() == error;
    }

    std::size_t muteReads_ = 0;
};

}  // namespace

// uses-cert: stamp GOLD BE87-75F9-F9E8-60F3
CtsWaiter::CtsWaiter(platform::ISpiDevice& bus,
                     const core::IMonotonicClock& clock,
                     IDelay& delay,
                     const platform::IGpioPin* intb) noexcept
    : bus_(bus), clock_(clock), delay_(delay), intb_(intb)
{
}

// uses-cert: stamp GOLD 649D-B0EF-97F9-E161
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

// uses-cert: stamp GOLD B7F1-D96A-78CD-DAB4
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

// uses-cert: stamp GOLD 379F-E5A3-041D-7345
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

// uses-cert: stamp GOLD 18A2-ED63-DC69-9110
bool CtsWaiter::isIntbAsserted() const
{
    if (intb_ == nullptr) {
        return false;
    }
    const auto level = intb_->readLevel();
    return level && *level == kIntbActiveLevel;
}

}  // namespace radio
