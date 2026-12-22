// uses-cert: stamp-file GOLD 8A37-EEF9-B1C0-6DD6
/// @file
/// Seam over the ESP-IDF restart call, with the delay the caller asks for.
#pragma once

#include "core/quantity.hpp"

namespace boot_shell {

/// Reboots the board after a delay, so that a reply can leave first.
// uses-cert: stamp GOLD 3AAB-DE7B-6C4F-F27F
class IEspRestartApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspRestartApi() = default;

    /// Waits for the delay, then reboots the board.
    virtual void restartAfter(core::Delay<core::ms> delay) = 0;
};

}  // namespace boot_shell
