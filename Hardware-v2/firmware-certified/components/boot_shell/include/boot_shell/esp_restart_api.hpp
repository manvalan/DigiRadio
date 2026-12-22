// uses-cert: stamp-file GOLD 5AAE-F849-CB61-6DBF
/// @file
/// Seam over the ESP-IDF restart call, with the delay the caller asks for.
#pragma once

#include "core/quantity.hpp"

namespace boot_shell {

/// Reboots the board after a delay.
// uses-cert: stamp GOLD 5F08-10E3-FC40-79EF
class IEspRestartApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspRestartApi() = default;

    /// Reboots the board once the delay has passed. Whether the call returns
    /// before that is up to the implementation.
    virtual void restartAfter(core::Delay<core::ms> delay) = 0;
};

}  // namespace boot_shell
