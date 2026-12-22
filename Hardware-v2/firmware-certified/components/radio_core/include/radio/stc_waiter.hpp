// uses-cert: stamp-file GOLD ECBC-3570-6503-6BA3
/// @file
/// Wait for the tune-complete flag (STCINT) of the Si4684.
#pragma once

#include <cstdint>

#include "radio/radio_error.hpp"
#include "radio/si_transport.hpp"
#include "radio/time_seams.hpp"

namespace radio {

/// Polls STATUS0 until the last tune has finished. INTB is not used.
// uses-cert: stamp GOLD 6286-717F-290F-8148
class StcWaiter {
public:
    /// The references must outlive the waiter.
    StcWaiter(SiTransport& transport,
              const core::IMonotonicClock& clock,
              IDelay& delay) noexcept;

    /// Ok once STCINT is set. Timeout when it is not set within timeoutMs;
    /// no poll starts after that limit. ChipMute or Bus from a read.
    [[nodiscard]] RadioStatus wait(core::Delay<core::ms> timeout);

private:
    /// Reads STATUS0 once; true when STCINT is set.
    [[nodiscard]] RadioResult<bool> pollOnce();

    SiTransport& transport_;
    const core::IMonotonicClock& clock_;
    IDelay& delay_;
};

}  // namespace radio
