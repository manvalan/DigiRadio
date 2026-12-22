// uses-cert: stamp-file GOLD 2962-0AC4-5A27-3A97
/// @file
/// Seam over the ESP-IDF call that blocks the calling task for a while.
#pragma once

#include "core/quantity.hpp"

namespace boot_shell {

/// Blocks the calling task. The boot path waits only through this seam.
// uses-cert: stamp GOLD 2178-B836-48B2-7774
class IEspDelayApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspDelayApi() = default;

    /// Blocks the calling task for the given time.
    virtual void delay(core::Delay<core::ms> duration) = 0;
};

}  // namespace boot_shell
