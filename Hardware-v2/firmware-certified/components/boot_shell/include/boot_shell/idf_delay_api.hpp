// uses-cert: stamp-file GOLD 473C-C56D-A2B6-4602
/// @file
/// ESP-IDF implementation of the delay seam. Compiled for the target only.
#pragma once

#include <cstdint>

#include "boot_shell/esp_delay_api.hpp"

namespace boot_shell {

/// Forwards the delay to the ESP-IDF task delay.
// uses-cert: stamp GOLD 643B-D283-3D23-0EA3
class IdfDelayApi final : public IEspDelayApi {
public:
    /// Blocks the calling task for the given number of milliseconds.
    void delayMs(std::uint32_t milliseconds) override;
};

}  // namespace boot_shell
