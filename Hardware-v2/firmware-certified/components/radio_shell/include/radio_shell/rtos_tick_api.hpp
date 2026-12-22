// uses-cert: stamp-file GOLD 6544-6312-A2E2-A289
/// @file
/// Seam over the RTOS tick: how long a tick lasts and a wait in ticks.
#pragma once

#include <cstdint>

#include "core/id.hpp"
#include "core/quantity.hpp"

namespace radio_shell {

/// Tag of a number of RTOS ticks.
// uses-cert: stamp GOLD 47E2-90A0-801F-143C
struct TickTag {
    using Rep = std::uint32_t;
};

/// A number of RTOS ticks.
using TickCount = core::Id<TickTag>;

/// The RTOS tick of the calling task.
// uses-cert: stamp GOLD 694C-C606-DD71-0301
class IRtosTickApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IRtosTickApi() = default;

    /// Milliseconds of one tick, at least 1.
    [[nodiscard]] virtual core::Delay<core::ms> tickPeriod() const = 0;

    /// Blocks the calling task until that many ticks have passed.
    virtual void delayTicks(TickCount ticks) = 0;
};

}  // namespace radio_shell
