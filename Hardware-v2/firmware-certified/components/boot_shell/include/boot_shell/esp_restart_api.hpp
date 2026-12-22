// uses-cert: stamp-file GOLD DF56-A19C-308F-91AC
/// @file
/// Seam over the ESP-IDF restart call, with the delay the caller asks for.
#pragma once

#include <cstdint>

#include "boot/restart_state.hpp"

namespace boot_shell {

/// Reboots the board after a delay.
// uses-cert: stamp GOLD F8D5-A1A6-172C-6875
class IEspRestartApi {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IEspRestartApi() = default;

    /// Reboots the board once delayMs milliseconds have passed. Whether the
    /// call returns before that is up to the implementation.
    virtual void restartAfter(std::uint32_t delayMs) = 0;
};

/// Restart seam that only programs the reboot, and so can tell whether one
/// is pending.
// uses-cert: stamp GOLD 0B96-F0AB-573A-03F7
class IEspDeferredRestart : public IEspRestartApi {
public:
    /// What has been done about a restart so far.
    [[nodiscard]] virtual boot::RestartState state() const noexcept = 0;
};

}  // namespace boot_shell
