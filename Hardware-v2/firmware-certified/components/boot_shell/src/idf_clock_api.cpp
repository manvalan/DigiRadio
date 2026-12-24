// uses-cert: stamp-file GOLD 34BB-40D6-1791-44EA
/// @file
/// ESP-IDF forwarder of the clock seam.

#include "boot_shell/idf_clock_api.hpp"

#include "esp_timer.h"

namespace boot_shell {

// uses-cert: stamp GOLD 9B6A-819B-8694-40A4
std::uint64_t IdfClockApi::microsSinceBoot() const
{
    return static_cast<std::uint64_t>(esp_timer_get_time());
}

}  // namespace boot_shell
