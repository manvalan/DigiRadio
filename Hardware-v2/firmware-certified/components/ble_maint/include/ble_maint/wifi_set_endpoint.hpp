// uses-cert: stamp-file GOLD 2932-9E2E-550C-F333
/// @file
/// Endpoint that stores new Wi-Fi credentials, for the maintenance BLE.
#pragma once

#include "boot/endpoint.hpp"
#include "boot/wifi_credential_sink.hpp"
#include "boot/wifi_roaming.hpp"

namespace ble_maint {

/// On POST, reads `{"ssid":"..","password":".."}` and stores the credentials
/// when they are valid. The answers never repeat the values.
// uses-cert: stamp GOLD 7B96-127A-BEAA-22CE
class WifiSetEndpoint final : public boot::IEndpoint {
public:
    /// Stores through the sink while the flash is free. Both must outlive the
    /// endpoint.
    WifiSetEndpoint(boot::IWifiCredentialSink& sink,
                    const boot::IOtaState& busy) noexcept;

    /// Answers a request to set the Wi-Fi credentials.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    boot::IWifiCredentialSink& sink_;
    const boot::IOtaState& busy_;
};

}  // namespace ble_maint
