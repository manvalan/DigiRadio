// uses-cert: stamp-file GOLD 6091-359D-DD3F-71A7
/// @file
/// Clock forwarder.

#include "storage_shell/idf_clock.hpp"

#include "esp_timer.h"
#include "storage_shell/storage_shell_constants.hpp"

namespace storage_shell {

// uses-cert: stamp GOLD 8AED-5E44-7989-F029
std::uint32_t IdfClock::nowMs() const
{
    const std::int64_t micros = esp_timer_get_time();
    return static_cast<std::uint32_t>(micros / kMicrosPerMilli);
}

}  // namespace storage_shell
