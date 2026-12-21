// uses-cert: stamp-file GOLD 59BD-33C6-476F-17B1
/// @file
/// ESP-IDF forwarder of the reset-cause seam.

#include "boot_shell/idf_reset_api.hpp"

#include "boot_shell/esp_constants.hpp"
#include "esp_system.h"

namespace boot_shell {

// uses-cert: stamp GOLD AA4C-B495-41F1-C076
EspCode IdfResetApi::resetCauseCode() const
{
    return static_cast<EspCode>(esp_reset_reason());
}

}  // namespace boot_shell
