// uses-cert: stamp-file GOLD F953-BC2F-B3DC-5B34
/// @file
/// Wait for the tune-complete flag.

#include "radio/stc_waiter.hpp"

#include <algorithm>
#include <array>

#include "radio/fm_signal.hpp"
#include "radio/tuner_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 1920-BB70-1A87-0E70
StcWaiter::StcWaiter(SiTransport& transport,
                     const IClockMs& clock,
                     IDelay& delay) noexcept
    : transport_(transport), clock_(clock), delay_(delay)
{
}

// uses-cert: stamp GOLD 5BC4-127F-0966-3EA3
RadioStatus StcWaiter::wait(std::uint64_t timeoutMs)
{
    const std::uint64_t deadline = clock_.nowMs() + timeoutMs;
    auto done = pollOnce();
    while (done && !*done) {
        const std::uint64_t now = clock_.nowMs();
        if (now >= deadline) {
            return std::unexpected(RadioError::Timeout);
        }
        delay_.waitMs(static_cast<std::uint32_t>(
            std::min<std::uint64_t>(kStcPollPeriodMs, deadline - now)));
        done = pollOnce();
    }
    if (!done) {
        return std::unexpected(done.error());
    }
    return {};
}

// uses-cert: stamp GOLD E6A1-12A2-E25E-FF17
RadioResult<bool> StcWaiter::pollOnce()
{
    std::array<std::uint8_t, kStcReplyBytes> buffer{};
    return transport_.readReply(buffer).transform(
        [](const SiReply& reply) { return stcReached(reply); });
}

}  // namespace radio
