// uses-cert: stamp-file GOLD FB32-7D56-28FD-D1E5
/// @file
/// Uptime of the board, read from the timer seam in whole milliseconds.
#pragma once

#include <cstdint>

#include "boot/clock.hpp"
#include "boot_shell/esp_clock_api.hpp"

namespace boot_shell {

/// Clock of the boot path over the timer seam, which must outlive it.
// uses-cert: stamp GOLD 10B1-7CED-FB38-FCFE
class ClockAdapter final : public boot::IClock {
public:
    /// Reads the timer through the given seam.
    explicit ClockAdapter(const IEspClockApi& timer) noexcept;

    /// Milliseconds since the boot, truncated to whole milliseconds.
    [[nodiscard]] std::uint32_t nowMs() const override;

private:
    const IEspClockApi& timer_;
};

}  // namespace boot_shell
