// uses-cert: stamp-file GOLD DBFA-B28E-294F-AA46
/// @file
/// Seam over the RTOS tick: how long a tick lasts and a wait in ticks.
#pragma once

#include <cstdint>

namespace radio_shell {

/// The RTOS tick of the calling task.
// uses-cert: stamp GOLD 1A25-3A9A-84E7-F9F7
class IRtosTickApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IRtosTickApi() = default;

    /// Milliseconds of one tick, at least 1.
    [[nodiscard]] virtual std::uint32_t tickPeriodMs() const = 0;

    /// Blocks the calling task until that many ticks have passed.
    virtual void delayTicks(std::uint32_t ticks) = 0;
};

}  // namespace radio_shell
