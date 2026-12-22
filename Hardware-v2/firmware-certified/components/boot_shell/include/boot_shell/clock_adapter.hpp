// uses-cert: stamp-file GOLD 9A63-2267-71E7-3DF5
/// @file
/// Monotonic clock of the board, read from the timer seam in milliseconds.
#pragma once

#include "boot_shell/esp_clock_api.hpp"
#include "core/monotonic_clock.hpp"

namespace boot_shell {

/// Clock of the board over the timer seam, which must outlive it.
// uses-cert: stamp GOLD 8461-C3FB-6074-B2B5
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
