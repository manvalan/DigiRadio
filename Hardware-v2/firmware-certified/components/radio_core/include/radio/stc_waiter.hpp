// uses-cert: stamp-file GOLD 37A4-CA0D-2E9D-814F
/// @file
/// Wait for the tune-complete flag (STCINT) of the Si4684.
#pragma once

#include <cstdint>

#include "radio/radio_error.hpp"
#include "radio/si_transport.hpp"
#include "radio/time_seams.hpp"

namespace radio {

/// Polls STATUS0 until the last tune has finished. INTB is not used.
// uses-cert: stamp GOLD E1E5-6864-8EC4-1D33
class StcWaiter {
public:
    /// The references must outlive the waiter.
    StcWaiter(SiTransport& transport,
              const IClockMs& clock,
              IDelay& delay) noexcept;

    /// Ok once STCINT is set. Timeout when it is not set within timeoutMs;
    /// no poll starts after that limit. ChipMute or Bus from a read.
    [[nodiscard]] RadioStatus wait(std::uint64_t timeoutMs);

private:
    /// Reads STATUS0 once; true when STCINT is set.
    [[nodiscard]] RadioResult<bool> pollOnce();

    SiTransport& transport_;
    const IClockMs& clock_;
    IDelay& delay_;
};

}  // namespace radio
