// uses-cert: stamp-file GOLD D13C-18B3-A087-E98D
/// @file
/// Clock forwarder.

#include "storage_shell/idf_clock.hpp"

#include "esp_timer.h"
#include "storage_shell/storage_shell_constants.hpp"

namespace storage_shell {

// uses-cert: stamp GOLD B378-C020-69E5-DCF6
std::uint32_t IdfClock::nowMs() const
{
    const std::int64_t micros = esp_timer_get_time();
    return static_cast<std::uint32_t>(micros / kMicrosPerMilli);
}

}  // namespace storage_shell
