// uses-cert: stamp-file GOLD 190E-4AA6-BC80-CC0D
/// @file
/// ESP-IDF forwarders of the mDNS seam.

#include "net_shell/idf_mdns_api.hpp"

#include <string>

#include "boot_shell/esp_result.hpp"
#include "mdns.h"

namespace net_shell {

// uses-cert: stamp GOLD 1D90-0F74-7CA4-A43C
boot_shell::EspResult<void> IdfMdnsApi::init()
{
    return boot_shell::statusOf(mdns_init());
}

// uses-cert: stamp GOLD 9F7B-F244-BFB1-53E4
boot_shell::EspResult<void> IdfMdnsApi::setHostname(
    const std::string& hostname)
{
    return boot_shell::statusOf(mdns_hostname_set(hostname.c_str()));
}

// uses-cert: stamp GOLD 5ED0-349D-000A-B679
boot_shell::EspResult<void> IdfMdnsApi::addService(const MdnsService& service)
{
    return boot_shell::statusOf(
        mdns_service_add(service.instance, service.type, service.proto,
                         service.port, nullptr, 0));
}

}  // namespace net_shell
