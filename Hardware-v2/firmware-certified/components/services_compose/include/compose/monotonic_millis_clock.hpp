// uses-cert: stamp-file GOLD 89DC-1D9D-C4E2-E8F6
/// @file
/// The clock of the board, as the services ask it.
#pragma once

#include "core/monotonic_clock.hpp"
#include "svc/millis_clock.hpp"

namespace compose {

/// svc::IMillisClock over the monotonic clock of the board, so that what the
/// services date and what the board dates are on one time line.
// uses-cert: stamp GOLD BCF5-2CC7-DEF2-EB5E
class MonotonicMillisClock final : public svc::IMillisClock {
public:
    /// The clock of the board must outlive this.
    explicit MonotonicMillisClock(const core::IMonotonicClock& board) noexcept;

    /// The time since boot.
    [[nodiscard]] core::Instant<core::ms> now() const override;

private:
    const core::IMonotonicClock& board_;
};

}  // namespace compose
