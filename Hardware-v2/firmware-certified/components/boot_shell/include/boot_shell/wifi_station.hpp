// uses-cert: stamp-file GOLD 0C69-5666-C6A8-2384
/// @file
/// The Wi-Fi station of the board: joins the home network and retries with
/// the backoff of ReconnectPolicy, driven by the link events.
#pragma once

#include <expected>
#include <string>

#include "boot/boot_error.hpp"
#include "boot/reconnect_policy.hpp"
#include "boot/station_radio.hpp"
#include "boot/wifi.hpp"
#include "boot/wifi_credentials.hpp"
#include "boot_shell/esp_wifi_api.hpp"
#include "boot_shell/scan_turn.hpp"
#include "core/periodic.hpp"

namespace boot_shell {

/// Connects the station through the Wi-Fi seam. The link is sampled by tick:
/// a lost link is joined again after the backoff delay of ReconnectPolicy.
/// No event handler of the driver is involved. A join after a lost link is
/// asked in a turn of the radio, so that it does not cut a scan short.
// uses-cert: stamp GOLD 271E-8CB0-73B3-6C20
class WifiStation final : public boot::IWifi,
                          public boot::IStationRadio,
                          public core::IPeriodic {
public:
    /// Drives the station through the seam and shares the turn of the radio
    /// with the scans; both must outlive the station.
    WifiStation(IEspWifiApi& api, ScanTurn& turn) noexcept;

    /// Starts the station once, then joins the network with the credentials.
    [[nodiscard]] std::expected<void, boot::BootError> connect(
        const boot::WifiCredentials& credentials) override;

    /// Starts the radio in station mode once, keeping an access point on.
    [[nodiscard]] std::expected<void, boot::BootError> ensureStarted()
        override;

    /// True while the station holds an address on the network.
    [[nodiscard]] bool isConnected() const override;

    /// Address of the station, empty when it has none.
    [[nodiscard]] std::string ipAddress() const override;

    /// Samples the link at the given instant: a link that is up restarts the
    /// backoff; a link that is down is joined again once the backoff delay
    /// has passed and the radio is free; while a scan holds it the join is
    /// left for a later tick, and no attempt is counted. The first sample
    /// after connect starts a grace in which a
    /// missing address is not counted. Does nothing before connect.
    void tick(core::Instant<core::ms> now) override;

private:
    /// Where the station stands between the first join and a lost link.
    enum class Phase {
        NotJoined,   ///< connect has not joined yet: nothing to sample
        JustJoined,  ///< joined, the first sample starts the grace
        Grace,       ///< waiting for the first address, not counted
        Online,      ///< the last sample found an address
        Waiting      ///< a retry is armed for nextJoin_
    };

    [[nodiscard]] std::expected<void, boot::BootError> applyCredentials(
        const boot::WifiCredentials& credentials);
    [[nodiscard]] std::expected<void, boot::BootError> joinNetwork();
    void advance(core::Instant<core::ms> now);
    void armRetry(core::Instant<core::ms> now);
    void retryIfDue(core::Instant<core::ms> now);
    [[nodiscard]] bool isDue(core::Instant<core::ms> now) const noexcept;

    IEspWifiApi& api_;
    ScanTurn& turn_;
    boot::ReconnectPolicy policy_;
    bool started_ = false;
    Phase phase_ = Phase::NotJoined;
    core::Instant<core::ms> nextJoin_{core::Delay<core::ms>{0}};
};

}  // namespace boot_shell
