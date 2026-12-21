// uses-cert: stamp-file GOLD 3EBC-1D00-9104-D50E
/// @file
/// ESP-IDF implementation of the clock seam. Compiled for the target only.
#pragma once

#include <cstdint>

#include "boot_shell/esp_clock_api.hpp"

namespace boot_shell {

/// Forwards the clock read to the ESP-IDF timer.
// uses-cert: stamp GOLD 53BD-3E3A-612B-C7B7
class IdfClockApi final : public IEspClockApi {
public:
    /// Microseconds since the boot, from the ESP-IDF timer.
    [[nodiscard]] std::uint64_t microsSinceBoot() const override;
};

}  // namespace boot_shell
