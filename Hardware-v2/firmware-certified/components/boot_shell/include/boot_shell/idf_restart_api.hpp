// uses-cert: stamp-file GOLD DACC-9ED0-9CC8-A029
/// @file
/// ESP-IDF implementation of the restart seam.
#pragma once

#include <cstdint>

#include "boot_shell/esp_restart_api.hpp"

namespace boot_shell {

/// Waits in the calling task, then reboots through ESP-IDF. Compiled for the
/// target only.
// uses-cert: stamp GOLD 15BA-F1F7-4B38-9B43
class IdfRestartApi final : public IEspRestartApi {
public:
    /// Waits for the delay, then reboots the board.
    void restartAfter(core::Delay<core::ms> delay) override;
};

}  // namespace boot_shell
