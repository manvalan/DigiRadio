// uses-cert: stamp-file GOLD A240-2351-DBFF-CD7D
/// @file
/// Monotonic clock of the board, read from the timer seam in milliseconds.
#pragma once

#include "boot_shell/esp_clock_api.hpp"
#include "core/monotonic_clock.hpp"

namespace boot_shell {

/// Clock of the board over the timer seam, which must outlive it.
// uses-cert: stamp GOLD 7702-1B84-65C5-F6A1
class ClockAdapter final : public core::IMonotonicClock {
public:
    /// Reads the timer through the given seam.
    explicit ClockAdapter(const IEspClockApi& timer) noexcept;

    /// The instant of the timer, truncated to whole milliseconds.
    [[nodiscard]] core::Instant<core::ms> now() const override;

private:
    const IEspClockApi& timer_;
};

}  // namespace boot_shell
