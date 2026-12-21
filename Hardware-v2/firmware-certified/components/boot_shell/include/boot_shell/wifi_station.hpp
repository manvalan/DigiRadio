// uses-cert: stamp-file GOLD 57C0-80E2-EF53-B2CE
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
// uses-cert: stamp GOLD D918-3A3B-F144-9A02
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
    /// has passed. The first sample after connect starts a grace in which a
    /// missing address is not counted. Does nothing before connect.
    void tick(std::uint32_t nowMs) override;

private:
    /// Where the station stands between the first join and a lost link.
    enum class Phase {
        NotJoined,   ///< connect has not joined yet: nothing to sample
        JustJoined,  ///< joined, the first sample starts the grace
        Grace,       ///< waiting for the first address, not counted
        Online,      ///< the last sample found an address
        Waiting      ///< a retry is armed for nextJoinMs_
    };

    [[nodiscard]] std::expected<void, boot::BootError> ensureStarted();
    [[nodiscard]] std::expected<void, boot::BootError> applyCredentials(
        const boot::WifiCredentials& credentials);
    [[nodiscard]] std::expected<void, boot::BootError> joinNetwork();
    void advance(std::uint32_t nowMs);
    void armRetry(std::uint32_t nowMs);
    void retryIfDue(std::uint32_t nowMs);
    [[nodiscard]] bool isDue(std::uint32_t nowMs) const noexcept;

    IEspWifiApi& api_;
    boot::ReconnectPolicy policy_;
    bool started_ = false;
    Phase phase_ = Phase::NotJoined;
    std::uint32_t nextJoinMs_ = 0;
};

}  // namespace boot_shell
