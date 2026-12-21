// uses-cert: stamp-file GOLD 8B40-A658-34B5-DA0C
/// @file
/// Wide clock forwarder.

#include "ble_shell/idf_wide_clock.hpp"

#include "ble_maint/ble_constants.hpp"
#include "esp_timer.h"

namespace ble_shell {

// uses-cert: stamp GOLD 3272-12B8-9E92-D9AA
std::uint64_t IdfWideClock::nowMs() const
{
    const std::int64_t micros = esp_timer_get_time();
    return static_cast<std::uint64_t>(micros / ble_maint::kMicrosPerMilli);
}

}  // namespace ble_shell
