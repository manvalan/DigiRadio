// uses-cert: stamp-file GOLD 8329-4952-2917-BEBE
/// @file
/// ESP-IDF forwarders of the mDNS seam.

#include "net_shell/idf_mdns_api.hpp"

#include <string>

#include "boot_shell/esp_result.hpp"
#include "mdns.h"

namespace net_shell {

// uses-cert: stamp GOLD 978C-E818-7E0C-1A09
boot_shell::EspResult<void> IdfMdnsApi::init()
{
    return boot_shell::statusOf(mdns_init());
}

// uses-cert: stamp GOLD 61BB-FBE2-1254-4DF4
boot_shell::EspResult<void> IdfMdnsApi::setHostname(
    const std::string& hostname)
{
    return boot_shell::statusOf(mdns_hostname_set(hostname.c_str()));
}

// uses-cert: stamp GOLD FA83-F849-E34C-146A
boot_shell::EspResult<void> IdfMdnsApi::addService(const MdnsService& service)
{
    return boot_shell::statusOf(
        mdns_service_add(service.instance, service.type, service.proto,
                         service.port, nullptr, 0));
}

}  // namespace net_shell
