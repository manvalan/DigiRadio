// uses-cert: stamp-file GOLD B469-01E0-F8A9-37FE
/// @file
/// Wait for the tune-complete flag.

#include "radio/stc_waiter.hpp"

#include <algorithm>
#include <array>

#include "radio/fm_signal.hpp"
#include "radio/tuner_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD FA26-D792-374C-6CA2
StcWaiter::StcWaiter(SiTransport& transport,
                     const core::IMonotonicClock& clock,
                     IDelay& delay) noexcept
    : transport_(transport), clock_(clock), delay_(delay)
{
}

// uses-cert: stamp GOLD 5121-FD70-27C6-AF49
RadioStatus StcWaiter::wait(core::Delay<core::ms> timeout)
{
    const core::Instant<core::ms> deadline = clock_.now() + timeout;
    auto done = pollOnce();
    while (done && !*done) {
        const core::Instant<core::ms> now = clock_.now();
        if (now >= deadline) {
            return std::unexpected(RadioError::Timeout);
        }
        delay_.wait(std::min(kStcPollPeriod, deadline - now));
        done = pollOnce();
    }
    if (!done) {
        return std::unexpected(done.error());
    }
    return {};
}

// uses-cert: stamp GOLD FD74-FA76-E9AA-8CF1
RadioResult<bool> StcWaiter::pollOnce()
{
    std::array<std::uint8_t, kStcReplyBytes> buffer{};
    return transport_.readReply(buffer).transform(
        [](const SiReply& reply) { return stcReached(reply); });
}

}  // namespace radio
