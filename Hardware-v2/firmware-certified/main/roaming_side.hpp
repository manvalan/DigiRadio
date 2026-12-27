// uses-cert: stamp-file GOLD 3A2E-4EFB-B8E8-0A48
/// @file
/// Roaming between the nodes of the network, with the update state and the
/// power an update needs.
#pragma once

#include <optional>

#include "boot/http_listener.hpp"
#include "boot/network_stack_status.hpp"
#include "boot/network_up_start.hpp"
#include "boot/ota_activity_sink.hpp"
#include "boot/periodic_compose.hpp"
#include "boot/roaming_service.hpp"
#include "boot/safe_slot_arbiter.hpp"
#include "boot/wifi_status.hpp"
#include "boot_shell/esp_wifi_roaming.hpp"
#include "boot_shell/periodic_task.hpp"
#include "boot_shell/wifi_station.hpp"
#include "composition/battery_update_power.hpp"
#include "recovery_shell/claiming_ota_sink.hpp"
#include "recovery_shell/flash_busy_state.hpp"
#include "setup_ap/dormant_periodic.hpp"

namespace firmware {

struct RadioSeams;

/// What an upload of the firmware passes: the battery, then the slot that the
/// installer of the recovery image writes too.
// uses-cert: stamp GOLD C15A-8DD2-E0BC-9865
struct FlashGuard {
    /// The upload reaches the given sink only while it holds the slot; the
    /// same sink tells whether an update is running.
    // uses-cert: stamp GOLD 85FF-DC0F-4C94-2000
    explicit FlashGuard(boot::OtaActivitySink& update) noexcept
        : sink(update, claim), busy(update, claim)
    {
    }

    /// Whether the battery lets an update start; attached at the start.
    composition::BatteryUpdatePower power;
    /// Who writes the other slot.
    recovery_shell::SlotClaim claim;
    /// Who has the safe slot: a boot into it or the installer.
    boot::SafeSlotArbiter safeSlot;
    /// The sink of the upload route.
    recovery_shell::ClaimingOtaSink sink;
    /// What every consumer of the update state reads.
    recovery_shell::FlashBusyState busy;
};

/// Roaming between the nodes of the network: the sink of the update, the
/// service and what the Wi-Fi task runs.
// uses-cert: stamp GOLD 2DD0-3490-64CC-38ED
struct Roaming {
    /// Builds the roaming over the radio seams, the station and the sink of
    /// the firmware image.
    Roaming(RadioSeams& radio, boot_shell::WifiStation& station,
            boot::IOtaSink& sink);

    /// Tells whether an update is being received: wraps the sink.
    boot::OtaActivitySink update;
    /// The claim of the other slot, over the update state, and the battery.
    FlashGuard guard;
    /// Roaming interface of the core over the seam.
    boot_shell::EspWifiRoaming radio;
    /// Wi-Fi status: written by the Wi-Fi task, read by the health card.
    boot::WifiStatusCell status;
    /// Looks at the signal and moves to a better node.
    boot::RoamingService service;
    /// The service, at most once in every roaming poll period.
    boot::ThrottledPeriodic poll;
    /// What the Wi-Fi task runs: the station, then the throttled service.
    boot::PeriodicPair loop;
};

/// The application server and where its start is published.
// uses-cert: stamp GOLD 76EC-E97A-1836-419E
struct AppServer {
    /// Starts the server: registers its routes.
    boot::IHttpListener& server;
    /// Where its state is published.
    boot::NetworkStackStatusCell& status;
};

/// Starts the Wi-Fi task once, waking the setup access point first when it
/// is allowed, then the application server. A task that cannot start is not
/// asked again; a server that cannot start is, at the next call.
// uses-cert: stamp GOLD B0E8-D7C2-14C7-F00D
class NetworkUpStarter final : public boot::INetworkUpStart {
public:
    /// Uses the gate of the access point and the task, which must outlive it.
    // uses-cert: stamp GOLD 3ADC-461C-A04B-3BA0
    NetworkUpStarter(setup_ap::DormantPeriodic& gate,
                     boot_shell::PeriodicTask& task) noexcept
        : gate_(gate), task_(task)
    {
    }

    /// The first call wakes the gate when allowed and starts the task.
    // uses-cert: stamp GOLD 45B2-DB1A-2008-EFCC
    void start(boot::SetupAccess access) override
    {
        if (!networkUp_) {
            networkUp_ = true;
            startWifi(access);
        }
        startApp();
    }

    /// Takes the application server once the services it routes to exist:
    /// it starts now if the network is up, else with the network.
    // uses-cert: stamp GOLD E3D8-FBE5-D92B-7C83
    void serveApp(AppServer app)
    {
        app_.emplace(app);
        startApp();
    }

private:
    // uses-cert: stamp GOLD 30B2-B1DC-0546-B8CC
    void startWifi(boot::SetupAccess access)
    {
        if (access == boot::SetupAccess::Allowed) {
            gate_.wake();
        }
        static_cast<void>(task_.start());
    }

    // uses-cert: stamp GOLD D012-0730-9C6B-FFC9
    void startApp()
    {
        if (!networkUp_ || !app_ ||
            app_->status.appServer() == boot::AppServerStatus::Started) {
            return;
        }
        app_->status.setAppServer(app_->server.start()
                                      ? boot::AppServerStatus::Started
                                      : boot::AppServerStatus::Failed);
    }

    setup_ap::DormantPeriodic& gate_;
    boot_shell::PeriodicTask& task_;
    std::optional<AppServer> app_{};
    bool networkUp_ = false;
};

}  // namespace firmware
