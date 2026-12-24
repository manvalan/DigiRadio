// uses-cert: stamp-file GOLD 29B9-95FD-632F-FD1F
/// @file
/// Endpoint that stores new Wi-Fi credentials, for the maintenance BLE.
#pragma once

#include "boot/endpoint.hpp"
#include "boot/wifi_credential_sink.hpp"

namespace ble_maint {

/// On POST, reads `{"ssid":"..","password":".."}` and stores the credentials
/// when they are valid. The answers never repeat the values.
// uses-cert: stamp GOLD 6A3C-6957-2FC8-45D7
class WifiSetEndpoint final : public boot::IEndpoint {
public:
    /// Stores through the sink, which must outlive the endpoint.
    explicit WifiSetEndpoint(boot::IWifiCredentialSink& sink) noexcept;

    /// Answers a request to set the Wi-Fi credentials.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    boot::IWifiCredentialSink& sink_;
};

}  // namespace ble_maint
