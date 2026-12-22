// uses-cert: stamp-file GOLD 7295-DABF-ADDD-3E4C
/// @file
/// FreeRTOS implementation of the tick seam. Compiled for the target only.
#pragma once

#include <cstdint>

#include "radio_shell/rtos_tick_api.hpp"

namespace radio_shell {

/// Forwards the tick period and the wait to FreeRTOS.
// uses-cert: stamp GOLD 7A26-B48B-2738-4236
class IdfRtosTickApi final : public IRtosTickApi {
public:
    /// Milliseconds of one FreeRTOS tick.
    [[nodiscard]] std::uint32_t tickPeriodMs() const override;

    /// Blocks the calling task for that many ticks.
    void delayTicks(std::uint32_t ticks) override;
};

}  // namespace radio_shell
