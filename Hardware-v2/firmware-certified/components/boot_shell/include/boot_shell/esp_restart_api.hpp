// uses-cert: stamp-file GOLD 0070-3231-B51A-DA7C
/// @file
/// Seam over the ESP-IDF restart call, with the delay the caller asks for.
#pragma once

#include "core/quantity.hpp"

#include "boot/restart_state.hpp"

namespace boot_shell {

/// Reboots the board after a delay.
// uses-cert: stamp GOLD 6E4D-0051-47DA-A26C
class IEspRestartApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspRestartApi() = default;

    /// Reboots the board once the delay has passed. Whether the call returns
    /// before that is up to the implementation.
    virtual void restartAfter(core::Delay<core::ms> delay) = 0;
};

/// Restart seam that only programs the reboot, and so can tell whether one
/// is pending.
// uses-cert: stamp GOLD F75F-0BB1-9066-581B
class IEspDeferredRestart : public IEspRestartApi {
public:
    /// What has been done about a restart so far.
    [[nodiscard]] virtual boot::RestartState state() const noexcept = 0;
};

}  // namespace boot_shell
