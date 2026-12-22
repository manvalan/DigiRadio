// uses-cert: stamp-file GOLD FFC7-4C77-0853-37D3
/// @file
/// ESP-IDF implementation of the restart seam.
#pragma once

#include <cstdint>

#include "boot_shell/esp_restart_api.hpp"

namespace boot_shell {

/// Waits in the calling task, then reboots through ESP-IDF. Compiled for the
/// target only.
// uses-cert: stamp GOLD 8F42-731F-DD95-7C7C
class IdfRestartApi final : public IEspRestartApi {
public:
    /// Waits for the delay, then reboots the board.
    void restartAfter(core::Delay<core::ms> delay) override;
};

}  // namespace boot_shell
