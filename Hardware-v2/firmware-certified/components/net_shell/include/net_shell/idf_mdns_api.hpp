// uses-cert: stamp-file GOLD 48D6-0824-D3A1-4CAB
/// @file
/// ESP-IDF implementation of the mDNS seam, over the espressif/mdns
/// component. Compiled for the target only.
#pragma once

#include <string>

#include "net_shell/mdns_api.hpp"

namespace net_shell {

/// The mDNS responder of ESP-IDF. It follows the address changes of the
/// Wi-Fi and Ethernet interfaces by itself.
// uses-cert: stamp GOLD AD01-7412-7079-EDD3
class IdfMdnsApi final : public IMdnsApi {
public:
    /// Starts the responder and forwards its answer.
    [[nodiscard]] boot_shell::EspResult<void> init() override;

    /// Sets the hostname.
    [[nodiscard]] boot_shell::EspResult<void> setHostname(
        const std::string& hostname) override;

    /// Publishes the service, without TXT records.
    [[nodiscard]] boot_shell::EspResult<void> addService(
        const MdnsService& service) override;
};

}  // namespace net_shell
