// uses-cert: stamp-file GOLD 22FE-3DA6-9CC1-9220
/// @file
/// Wait for the tune-complete flag (STCINT) of the Si4684.
#pragma once

#include <cstdint>

#include "radio/radio_error.hpp"
#include "radio/si_transport.hpp"
#include "radio/time_seams.hpp"

namespace radio {

/// Polls STATUS0 until the last tune has finished. INTB is not used.
// uses-cert: stamp GOLD 2236-4336-9133-8193
class StcWaiter {
public:
    /// The references must outlive the waiter.
    StcWaiter(SiTransport& transport,
              const core::IMonotonicClock& clock,
              IDelay& delay) noexcept;

    /// Ok once STCINT is set. Timeout when it is not set within timeoutMs;
    /// no poll starts after that limit. ChipMute or Bus from a read.
    [[nodiscard]] RadioStatus wait(core::Delay<core::ms> timeout);

    /// The clock the wait is timed on.
    [[nodiscard]] const core::IMonotonicClock& clock() const noexcept;

private:
    /// Reads STATUS0 once; true when STCINT is set.
    [[nodiscard]] RadioResult<bool> pollOnce();

    SiTransport& transport_;
    const core::IMonotonicClock& clock_;
    IDelay& delay_;
};

}  // namespace radio
