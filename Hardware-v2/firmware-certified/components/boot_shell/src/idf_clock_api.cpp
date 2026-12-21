// uses-cert: stamp-file GOLD F794-E899-9174-7B7A
/// @file
/// ESP-IDF forwarder of the clock seam.

#include "boot_shell/idf_clock_api.hpp"

#include "esp_timer.h"

namespace boot_shell {

// uses-cert: stamp GOLD 4005-E7BB-894F-BF20
std::uint64_t IdfClockApi::microsSinceBoot() const
{
    return static_cast<std::uint64_t>(esp_timer_get_time());
}

}  // namespace boot_shell
