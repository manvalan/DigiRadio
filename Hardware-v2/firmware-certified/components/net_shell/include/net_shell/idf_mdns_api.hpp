// uses-cert: stamp-file GOLD 7AAE-FE24-BD09-79BB
/// @file
/// ESP-IDF implementation of the mDNS seam, over the espressif/mdns
/// component. Compiled for the target only.
#pragma once

#include <string>

#include "net_shell/mdns_api.hpp"

namespace net_shell {

/// The mDNS responder of ESP-IDF. It follows the address changes of the
/// Wi-Fi and Ethernet interfaces by itself.
// uses-cert: stamp GOLD 345B-2442-A62D-BFA5
class IdfMdnsApi final : public IMdnsApi {
public:
    /// Starts the responder, or finds it running.
    [[nodiscard]] boot_shell::EspResult<void> init() override;

    /// Sets the hostname.
    [[nodiscard]] boot_shell::EspResult<void> setHostname(
        const std::string& hostname) override;

    /// Publishes the service, without TXT records.
    [[nodiscard]] boot_shell::EspResult<void> addService(
        const MdnsService& service) override;
};

}  // namespace net_shell
