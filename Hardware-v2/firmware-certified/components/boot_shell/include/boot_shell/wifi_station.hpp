// uses-cert: stamp-file GOLD 40C2-EB30-5C62-AAF4
/// @file
/// The Wi-Fi station of the board: joins the home network and retries with
/// the backoff of ReconnectPolicy, driven by the link events.
#pragma once

#include <expected>
#include <string>

#include "boot/boot_error.hpp"
#include "boot/periodic.hpp"
#include "boot/reconnect_policy.hpp"
#include "boot/wifi.hpp"
#include "boot/wifi_credentials.hpp"
#include "boot_shell/esp_wifi_api.hpp"

namespace boot_shell {

/// Connects the station through the Wi-Fi seam. The link is sampled by tick:
/// a lost link is joined again after the backoff delay of ReconnectPolicy.
/// No event handler of the driver is involved.
// uses-cert: stamp GOLD EAD1-63AA-C7CB-2CC0
class WifiStation final : public boot::IWifi, public boot::IPeriodic {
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

    /// Samples the link at the given uptime: a link that is up restarts the
    /// backoff; a link that is down is joined again once the backoff delay
    /// has passed. Does nothing before connect.
    void tick(std::uint32_t nowMs) override;

private:
    [[nodiscard]] std::expected<void, boot::BootError> ensureStarted();
    [[nodiscard]] std::expected<void, boot::BootError> applyCredentials(
        const boot::WifiCredentials& credentials);
    [[nodiscard]] std::expected<void, boot::BootError> joinNetwork();
    void armRetry(std::uint32_t nowMs);
    void retryIfDue(std::uint32_t nowMs);

    IEspWifiApi& api_;
    boot::ReconnectPolicy policy_;
    bool started_ = false;
    bool joined_ = false;
    bool retryArmed_ = false;
    std::uint32_t nextJoinMs_ = 0;
};

}  // namespace boot_shell
