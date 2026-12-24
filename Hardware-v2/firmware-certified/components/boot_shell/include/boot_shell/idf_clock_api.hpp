// uses-cert: stamp-file GOLD AEDF-138A-4700-4AC5
/// @file
/// ESP-IDF implementation of the clock seam. Compiled for the target only.
#pragma once

#include <cstdint>

#include "boot_shell/esp_clock_api.hpp"

namespace boot_shell {

/// Forwards the clock read to the ESP-IDF timer.
// uses-cert: stamp GOLD 3364-229B-53EF-E263
class IdfClockApi final : public IEspClockApi {
public:
    /// Microseconds since the boot, from the ESP-IDF timer.
    [[nodiscard]] std::uint64_t microsSinceBoot() const override;
};

}  // namespace boot_shell
