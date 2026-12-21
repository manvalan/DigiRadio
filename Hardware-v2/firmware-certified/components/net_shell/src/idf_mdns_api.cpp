// uses-cert: stamp-file GOLD 1A36-4C85-CBBB-5EBB
/// @file
/// ESP-IDF forwarders of the mDNS seam.

#include "net_shell/idf_mdns_api.hpp"

#include <string>

#include "boot_shell/esp_result.hpp"
#include "mdns.h"

namespace net_shell {

// uses-cert: stamp GOLD C821-BF24-FA2F-C77B
boot_shell::EspResult<void> IdfMdnsApi::init()
{
    // ESP_ERR_INVALID_STATE is the answer of a responder already running. If
    // it ever means something else, setting the hostname fails and says so.
    const esp_err_t result = mdns_init();
    return boot_shell::statusOf(result == ESP_ERR_INVALID_STATE ? ESP_OK
                                                                : result);
}

// uses-cert: stamp GOLD 2107-8C04-3F21-6D16
boot_shell::EspResult<void> IdfMdnsApi::setHostname(
    const std::string& hostname)
{
    return boot_shell::statusOf(mdns_hostname_set(hostname.c_str()));
}

// uses-cert: stamp GOLD BFF1-72CA-6D58-9E4A
boot_shell::EspResult<void> IdfMdnsApi::addService(const MdnsService& service)
{
    return boot_shell::statusOf(
        mdns_service_add(service.instance, service.type, service.proto,
                         service.port, nullptr, 0));
}

}  // namespace net_shell
