// uses-cert: stamp-file GOLD A2E2-5370-0002-0AA3
/// @file
/// ESP-IDF forwarders of the network stack seam.

#include "boot_shell/idf_netif_api.hpp"

#include "boot_shell/esp_result.hpp"
#include "esp_event.h"
#include "esp_netif.h"

namespace boot_shell {

// uses-cert: stamp GOLD 8290-6AA6-AD1C-838A
EspResult<void> IdfNetifApi::initNetif()
{
    return statusOf(esp_netif_init());
}

// uses-cert: stamp GOLD 25F5-96C6-1FBC-DD47
EspResult<void> IdfNetifApi::createEventLoop()
{
    return statusOf(esp_event_loop_create_default());
}

}  // namespace boot_shell
