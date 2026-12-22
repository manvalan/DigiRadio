// uses-cert: stamp-file GOLD 063F-2DC3-9957-655B
/// @file
/// Wait for the tune-complete flag.

#include "radio/stc_waiter.hpp"

#include <algorithm>
#include <array>

#include "radio/fm_signal.hpp"
#include "radio/tuner_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 96F8-F9B3-9687-DECD
StcWaiter::StcWaiter(SiTransport& transport,
                     const core::IMonotonicClock& clock,
                     IDelay& delay) noexcept
    : transport_(transport), clock_(clock), delay_(delay)
{
}

// uses-cert: stamp GOLD B5D3-BE0C-4604-84D9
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

// uses-cert: stamp GOLD 82B1-A31B-360F-14D3
RadioResult<bool> StcWaiter::pollOnce()
{
    std::array<std::uint8_t, kStcReplyBytes> buffer{};
    return transport_.readReply(buffer).transform(
        [](const SiReply& reply) { return stcReached(reply); });
}

// uses-cert: stamp GOLD EDEF-6138-12CD-89C4
const core::IMonotonicClock& StcWaiter::clock() const noexcept
{
    return clock_;
}

}  // namespace radio
