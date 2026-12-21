// uses-cert: stamp-file GOLD 8130-BE92-E53B-49B3
/// @file
/// ESP-IDF implementation of the wide clock: the high-resolution timer, which
/// counts on 64 bits. Compiled for the target only.
#pragma once

#include <cstdint>

#include "ble_maint/wide_clock.hpp"

namespace ble_shell {

/// Uptime in milliseconds from esp_timer_get_time, which does not wrap.
// uses-cert: stamp GOLD 0FC0-F8F1-3D52-F728
class IdfWideClock final : public ble_maint::IWideClock {
public:
    /// Milliseconds since the boot.
    [[nodiscard]] std::uint64_t nowMs() const override;
};

}  // namespace ble_shell
