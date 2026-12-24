// uses-cert: stamp-file GOLD D35F-0F85-5D26-E81B
/// @file
/// ESP-IDF forwarder of the reset-cause seam.

#include "boot_shell/idf_reset_api.hpp"

#include "boot_shell/esp_constants.hpp"
#include "esp_system.h"

namespace boot_shell {

// uses-cert: stamp GOLD 3173-6883-A107-9438
EspCode IdfResetApi::resetCauseCode() const
{
    return static_cast<EspCode>(esp_reset_reason());
}

}  // namespace boot_shell
