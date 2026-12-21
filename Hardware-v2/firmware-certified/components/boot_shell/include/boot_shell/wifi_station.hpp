// uses-cert: stamp-file GOLD 78E1-3EBE-6751-FF3E
/// @file
/// The Wi-Fi station of the board: joins the home network and retries with
/// the backoff of ReconnectPolicy, driven by the link events.
#pragma once

#include <expected>
#include <string>

#include "boot/boot_error.hpp"
#include "boot/reconnect_policy.hpp"
#include "boot/wifi.hpp"
#include "boot/wifi_credentials.hpp"
#include "boot_shell/esp_wifi_api.hpp"
#include "boot_shell/wifi_link_listener.hpp"

namespace boot_shell {

/// Connects the station through the Wi-Fi seam. Nothing polls: a lost link
/// schedules the next join through the seam, after the backoff delay.
// uses-cert: stamp GOLD 79F6-CDD9-FF94-A1B5
class WifiStation final : public boot::IWifi, public IWifiLinkListener {
public:
    /// Drives the station through the seam, which must outlive the station.
    explicit WifiStation(IEspWifiApi& api) noexcept;

    /// Starts the station once, then joins the network with the credentials.
    [[nodiscard]] std::expected<void, boot::BootError> connect(
        const boot::WifiCredentials& credentials) override;

    /// True while the station holds an address on the network.
    [[nodiscard]] bool isConnected() const override;

    /// Address of the station, empty when it has none.
    [[nodiscard]] std::string ipAddress() const override;

    /// Clears the backoff: the link is up and the next loss starts again
    /// from the base delay.
    void onLinkUp() override;

    /// Schedules the next join after the current backoff delay, then lengthens
    /// the backoff.
    void onLinkDown() override;

private:
    [[nodiscard]] std::expected<void, boot::BootError> ensureStarted();
    [[nodiscard]] std::expected<void, boot::BootError> applyCredentials(
        const boot::WifiCredentials& credentials);
    [[nodiscard]] std::expected<void, boot::BootError> joinNetwork();

    IEspWifiApi& api_;
    boot::ReconnectPolicy policy_;
    bool started_ = false;
};

}  // namespace boot_shell
