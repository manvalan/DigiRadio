// uses-cert: stamp-file GOLD 5C44-F07D-2A17-004D
/// @file
/// ESP-IDF implementation of the restart seam.
#pragma once

#include <cstdint>

#include "boot_shell/esp_restart_api.hpp"

namespace boot_shell {

/// Waits in the calling task, then reboots through ESP-IDF. Compiled for the
/// target only.
// uses-cert: stamp GOLD 7EB6-A2D7-B22E-C8FC
class IdfRestartApi final : public IEspRestartApi {
public:
    /// Waits delayMs milliseconds, then reboots the board.
    void restartAfter(std::uint32_t delayMs) override;
};

}  // namespace boot_shell
