// uses-cert: stamp-file GOLD 8E3E-1C5A-7A90-4AE6
/// @file
/// The Wi-Fi station of the board: joins the home network and retries with
/// the backoff of ReconnectPolicy, driven by the link events.
#pragma once

#include <expected>
#include <string>

#include "boot/boot_error.hpp"
#include "boot/credential_chooser.hpp"
#include "boot/reconnect_policy.hpp"
#include "boot/wifi.hpp"
#include "boot/wifi_credentials.hpp"
#include "boot/wifi_status.hpp"
#include "boot_shell/esp_wifi_api.hpp"
#include "core/periodic.hpp"

namespace boot_shell {

/// Connects the station through the Wi-Fi seam. The link is sampled by tick:
/// a lost link is joined again after the backoff delay of ReconnectPolicy.
/// No event handler of the driver is involved. A join that ends without an
/// address is a failed attempt for the chooser; when the chooser moves to the
/// other store, or new credentials are saved, they are given to the driver
/// before the next join; a link that works is left alone.
// uses-cert: stamp GOLD 9D39-B4F5-B319-027C
class WifiStation final : public boot::IWifi, public core::IPeriodic {
public:
    /// Drives the station through the seam. The seam, the chooser of the
    /// credentials and the status cell must outlive the station.
    WifiStation(IEspWifiApi& api, boot::CredentialChooser& chooser,
                boot::WifiStatusCell& status) noexcept;

    /// Starts the station once, then joins the network with the credentials.
    [[nodiscard]] std::expected<void, boot::BootError> connect(
        const boot::WifiCredentials& credentials) override;

    /// True while the station holds an address on the network.
    [[nodiscard]] bool isConnected() const override;

    /// Address of the station, empty when it has none.
    [[nodiscard]] std::string ipAddress() const override;

    /// Samples the link at the given instant: a link that is up restarts the
    /// backoff; a link that is down is joined again once the backoff delay
    /// has passed. The first sample after connect starts a grace in which a
    /// missing address is not counted. Does nothing before connect.
    void tick(core::Instant<core::ms> now) override;

private:
    /// Where the station stands between the first join and a lost link.
    enum class Phase {
        NotJoined,   ///< connect has not joined yet: nothing to sample
        JustJoined,  ///< joined, the first sample starts the grace
        Grace,       ///< waiting for the first address, not counted
        Online,      ///< the last sample found an address
        Waiting,     ///< a retry is armed for nextJoin_, no join is running
        Retrying     ///< a retry has joined, judged at nextJoin_
    };

    /// What the driver already holds.
    enum class RadioState {
        NotStarted,  ///< the station has not started
        Started,     ///< started, the credentials must be given to it
        Configured   ///< it holds the credentials of the chooser
    };

    [[nodiscard]] std::expected<void, boot::BootError> ensureStarted();
    [[nodiscard]] std::expected<void, boot::BootError> applyCredentials(
        const boot::WifiCredentials& credentials);
    void advance(core::Instant<core::ms> now);
    void armRetry(core::Instant<core::ms> now);
    void retryIfDue(core::Instant<core::ms> now);
    void noteFailure();
    void joinAgain();

    IEspWifiApi& api_;
    boot::ReconnectPolicy policy_;
    RadioState radio_ = RadioState::NotStarted;
    Phase phase_ = Phase::NotJoined;
    core::Instant<core::ms> nextJoin_{core::Delay<core::ms>{0}};
    boot::CredentialChooser& chooser_;
    boot::WifiStatusCell& status_;
};

}  // namespace boot_shell
