// uses-cert: stamp-file GOLD 275F-8DC8-E994-11A7
/// @file
/// ESP-IDF forwarders of the network stack seam.

#include "boot_shell/idf_netif_api.hpp"

#include "boot_shell/esp_result.hpp"
#include "esp_event.h"
#include "esp_netif.h"

namespace boot_shell {

// uses-cert: stamp GOLD 8E79-1572-0729-E155
EspResult<void> IdfNetifApi::initNetif()
{
    return statusOf(esp_netif_init());
}

// uses-cert: stamp GOLD 15CD-4ADC-22C5-C7CD
EspResult<void> IdfNetifApi::createEventLoop()
{
    return statusOf(esp_event_loop_create_default());
}

}  // namespace boot_shell
