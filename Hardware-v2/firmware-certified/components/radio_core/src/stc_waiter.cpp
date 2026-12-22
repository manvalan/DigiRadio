// uses-cert: stamp-file GOLD 0BB1-2FFB-CB2F-6DFA
/// @file
/// Wait for the tune-complete flag.

#include "radio/stc_waiter.hpp"

#include <algorithm>
#include <array>

#include "radio/fm_signal.hpp"
#include "radio/tuner_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 8AE4-A62C-311D-DBED
StcWaiter::StcWaiter(SiTransport& transport,
                     const core::IMonotonicClock& clock,
                     IDelay& delay) noexcept
    : transport_(transport), clock_(clock), delay_(delay)
{
}

// uses-cert: stamp GOLD 220C-14CB-BBDF-5531
RadioStatus StcWaiter::wait(core::Delay<core::ms> timeout)
{
    const core::Instant<core::ms> deadline = clock_.now() + timeout;
    auto done = poll();
    while (done && *done == TuneProgress::Pending) {
        const core::Instant<core::ms> now = clock_.now();
        if (now >= deadline) {
            return std::unexpected(RadioError::Timeout);
        }
        delay_.wait(std::min(kStcPollPeriod, deadline - now));
        done = poll();
    }
    if (!done) {
        return std::unexpected(done.error());
    }
    return {};
}

// uses-cert: stamp GOLD 4BD8-28EC-BB13-6DFA
RadioResult<TuneProgress> StcWaiter::poll()
{
    std::array<std::uint8_t, kStcReplyBytes> buffer{};
    return transport_.readReply(buffer).transform(
        [](const SiReply& reply) {
            return stcReached(reply) ? TuneProgress::Done
                                     : TuneProgress::Pending;
        });
}

// uses-cert: stamp GOLD DA50-1B15-7BC9-16FC
const core::IMonotonicClock& StcWaiter::clock() const noexcept
{
    return clock_;
}

}  // namespace radio
