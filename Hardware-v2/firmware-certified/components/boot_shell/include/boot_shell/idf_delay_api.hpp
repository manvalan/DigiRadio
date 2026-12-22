// uses-cert: stamp-file GOLD 5D00-1C84-9848-8D5A
/// @file
/// ESP-IDF implementation of the delay seam. Compiled for the target only.
#pragma once

#include <cstdint>

#include "boot_shell/esp_delay_api.hpp"

namespace boot_shell {

/// Forwards the delay to the ESP-IDF task delay.
// uses-cert: stamp GOLD 2729-C660-6798-04E3
class IdfDelayApi final : public IEspDelayApi {
public:
    /// Blocks the calling task for the given time.
    void delay(core::Delay<core::ms> duration) override;
};

}  // namespace boot_shell
