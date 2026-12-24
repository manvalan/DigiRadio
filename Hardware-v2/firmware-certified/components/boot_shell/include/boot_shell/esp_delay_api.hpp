// uses-cert: stamp-file GOLD 6423-B2F1-0FA4-EE3A
/// @file
/// Seam over the ESP-IDF call that blocks the calling task for a while.
#pragma once

#include "core/quantity.hpp"

namespace boot_shell {

/// Blocks the calling task. The boot path waits only through this seam.
// uses-cert: stamp GOLD 3F91-19A1-C70D-94FD
class IEspDelayApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspDelayApi() = default;

    /// Blocks the calling task for the given time.
    virtual void delay(core::Delay<core::ms> duration) = 0;
};

}  // namespace boot_shell
