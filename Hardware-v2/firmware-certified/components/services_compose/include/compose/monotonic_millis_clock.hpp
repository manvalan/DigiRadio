// uses-cert: stamp-file GOLD FA5B-492A-9EC8-3332
/// @file
/// The clock of the board, as the services ask it.
#pragma once

#include "core/monotonic_clock.hpp"
#include "svc/millis_clock.hpp"

namespace compose {

/// svc::IMillisClock over the monotonic clock of the board, so that what the
/// services date and what the board dates are on one time line.
// uses-cert: stamp GOLD 4B83-AF2C-3CDF-0090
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
