// uses-cert: stamp-file GOLD 58A3-013A-4490-B18B
/// @file
/// Uptime for the radio code, read from the timer seam on 64 bits.
#pragma once

#include <cstdint>

#include "boot_shell/esp_clock_api.hpp"
#include "radio/time_seams.hpp"

namespace radio_shell {

/// Clock of the radio over the timer seam, which must outlive it.
// uses-cert: stamp GOLD 14B7-5CBA-4350-EC5D
class RadioClock final : public radio::IClockMs {
public:
    /// Reads the timer through the given seam.
    explicit RadioClock(const boot_shell::IEspClockApi& timer) noexcept;

    /// Whole milliseconds since the boot; never wraps at 32 bits.
    [[nodiscard]] std::uint64_t nowMs() const override;

private:
    const boot_shell::IEspClockApi& timer_;
};

}  // namespace radio_shell
