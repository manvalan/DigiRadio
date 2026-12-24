// uses-cert: stamp-file GOLD 8AA1-A84D-1578-958D
/// @file
/// ESP-IDF implementation of the delay seam. Compiled for the target only.
#pragma once

#include <cstdint>

#include "boot_shell/esp_delay_api.hpp"

namespace boot_shell {

/// Forwards the delay to the ESP-IDF task delay.
// uses-cert: stamp GOLD 80E9-BF77-B669-0134
class IdfDelayApi final : public IEspDelayApi {
public:
    /// Blocks the calling task for the given time.
    void delay(core::Delay<core::ms> duration) override;
};

}  // namespace boot_shell
