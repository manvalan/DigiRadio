// uses-cert: stamp-file GOLD 8162-A518-F0DA-5733
/// @file
/// FreeRTOS implementation of the tick seam. Compiled for the target only.
#pragma once

#include <cstdint>

#include "radio_shell/rtos_tick_api.hpp"

namespace radio_shell {

/// Forwards the tick period and the wait to FreeRTOS.
// uses-cert: stamp GOLD 26C4-72AE-6CC6-7B32
class IdfRtosTickApi final : public IRtosTickApi {
public:
    /// Milliseconds of one FreeRTOS tick.
    [[nodiscard]] core::Delay<core::ms> tickPeriod() const override;

    /// Blocks the calling task for that many ticks.
    void delayTicks(TickCount ticks) override;
};

}  // namespace radio_shell
