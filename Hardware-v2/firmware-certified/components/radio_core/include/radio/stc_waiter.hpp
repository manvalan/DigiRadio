// uses-cert: stamp-file GOLD 316C-C196-817A-505C
/// @file
/// Wait for the tune-complete flag (STCINT) of the Si4684.
#pragma once

#include <cstdint>

#include "radio/radio_error.hpp"
#include "radio/si_transport.hpp"
#include "radio/time_seams.hpp"

namespace radio {

/// Polls STATUS0 until the last tune has finished. INTB is not used.
/// Where a tune in two steps stands.
enum class TuneProgress : std::uint8_t { Pending, Done };

// uses-cert: stamp GOLD DD54-0255-4502-1338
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

    /// One look at STCINT, without waiting.
    [[nodiscard]] RadioResult<TuneProgress> poll();

private:
    /// Reads STATUS0 once; true when STCINT is set.

    SiTransport& transport_;
    const core::IMonotonicClock& clock_;
    IDelay& delay_;
};

}  // namespace radio
