// uses-cert: stamp-file GOLD 9F5A-C54E-1367-5386
/// @file
/// Seam over the wait that keeps the CPU: it does not give up the core.
#pragma once

#include "core/quantity.hpp"

namespace dsp_shell {

/// Spins for short waits, finer than the RTOS tick.
// uses-cert: stamp GOLD F3A8-AFF2-27FF-4467
class IBusyWaitApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IBusyWaitApi() = default;

    /// Returns after at least this time.
    virtual void spin(core::Delay<core::us> time) = 0;
};

}  // namespace dsp_shell
