// uses-cert: stamp-file GOLD 28BA-730A-41F6-9D27
/// @file
/// Wait for the tune-complete flag.

#include "radio/stc_waiter.hpp"

#include <algorithm>
#include <array>

#include "radio/fm_signal.hpp"
#include "radio/tuner_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD FF42-9106-17D0-EE03
StcWaiter::StcWaiter(SiTransport& transport,
                     const core::IMonotonicClock& clock,
                     IDelay& delay) noexcept
    : transport_(transport), clock_(clock), delay_(delay)
{
}

// uses-cert: stamp GOLD 7C4A-DEB8-A9F8-D055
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

// uses-cert: stamp GOLD 73FE-2527-C7AC-A592
RadioResult<TuneProgress> StcWaiter::poll()
{
    std::array<std::uint8_t, kStcReplyBytes> buffer{};
    return transport_.readReply(buffer).transform(
        [](const SiReply& reply) {
            return stcReached(reply) ? TuneProgress::Done
                                     : TuneProgress::Pending;
        });
}

// uses-cert: stamp GOLD 1C48-AAB8-195C-7450
const core::IMonotonicClock& StcWaiter::clock() const noexcept
{
    return clock_;
}

}  // namespace radio
