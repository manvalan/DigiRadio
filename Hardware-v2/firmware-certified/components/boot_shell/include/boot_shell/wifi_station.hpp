// uses-cert: stamp-file GOLD 613C-B47C-D9A6-D56F
/// @file
/// The Wi-Fi station of the board: joins the home network and retries with
/// the backoff of ReconnectPolicy, driven by the link events.
#pragma once

#include <expected>
#include <optional>
#include <string>

#include "boot/boot_error.hpp"
#include "boot/join_plan.hpp"
#include "boot/joined_network_record.hpp"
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
/// No event handler of the driver is involved. Every join is asked in a turn
/// of the radio, so that it does not cut a scan short.
// uses-cert: stamp GOLD CADB-4921-E9DE-0E3E
class WifiStation final : public boot::IWifi,
                          public boot::IStationRadio,
                          public core::IPeriodic {
public:
    /// Drives the station through the seam and shares the turn of the radio
    /// with the scans; both must outlive the station.
    WifiStation(IEspWifiApi& api, ScanTurn& turn) noexcept;

    /// Asks the plan before each retry which network to join. It must
    /// outlive the station; set it before the Wi-Fi task starts.
    void follow(boot::IJoinPlan& plan) noexcept;

    /// Starts the station once, then joins the network with the credentials.
    /// While a scan holds the radio this is no failure: the credentials are
    /// kept, success is returned and tick joins once the radio is free.
    /// While a join is in flight no setting changes: the same network does
    /// nothing, another one is joined by tick once the flight is over.
    [[nodiscard]] std::expected<void, boot::BootError> connect(
        const boot::WifiCredentials& credentials) override;

    /// Starts the radio in station mode once, keeping an access point on.
    [[nodiscard]] std::expected<void, boot::BootError> ensureStarted()
        override;

    /// True while the station holds an address on the network.
    [[nodiscard]] bool isConnected() const override;

    /// Address of the station, empty when it has none.
    [[nodiscard]] std::string ipAddress() const override;

    /// The network of the last join the driver accepted. Refused settings
    /// leave it as it was; a join refused after its settings were taken
    /// empties it.
    [[nodiscard]] const boot::JoinedNetworkRecord& joined() const noexcept;

    /// Samples the link at the given instant: a link that is up restarts the
    /// backoff; a link that is down is joined again once the backoff delay
    /// has passed and the radio is free; while a scan holds it the join is
    /// left for a later tick, and no attempt is counted. The first sample
    /// after connect starts a grace in which a
    /// missing address is not counted. A join that connect had to put off
    /// comes before all this when the station is online or has not joined
    /// yet; while retrying it takes the place of the next retry. A missing
    /// address is told to the record. Does nothing before connect.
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

    [[nodiscard]] std::expected<void, boot::BootError> joinWith(
        const boot::WifiCredentials& credentials);
    void joinPendingIfFree(core::Instant<core::ms> now);
    void advance(core::Instant<core::ms> now);
    void retryIfDue(core::Instant<core::ms> now);

    /// The waits between the attempts on a lost link.
    // uses-cert: stamp GOLD 3879-E8ED-B163-3296
    struct Backoff {
        boot::ReconnectPolicy policy;
        /// Instant of the next attempt.
        core::Instant<core::ms> next{core::Delay<core::ms>{0}};

        /// Counts a failure and sets the next attempt after it.
        void wait(core::Instant<core::ms> now);
    };

    IEspWifiApi& api_;
    ScanTurn& turn_;
    Backoff backoff_;
    bool started_ = false;
    Phase phase_ = Phase::NotJoined;
    /// What connect was last given. No lock: only the boot (before the
    /// Wi-Fi task starts) and the Wi-Fi task touch it. A caller from another
    /// task must add one first.
    // uses-cert: stamp GOLD 56D3-4AA7-BDC7-59A4
    struct Joins {
        /// Credentials whose join waits for the turn of the radio or for
        /// the end of the join in flight.
        std::optional<boot::WifiCredentials> pending;
        /// Credentials of the last accepted join.
        boot::JoinedNetworkRecord accepted;
        /// Who names the network of a retry, none at first.
        boot::IJoinPlan* plan = nullptr;
    };
    Joins joins_;
};

}  // namespace boot_shell
