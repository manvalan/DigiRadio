// uses-cert: stamp-file GOLD 3099-0F18-E8ED-84C2
/// @file
/// Roaming between the nodes of the network, with the update state and the
/// power an update needs.
#pragma once

#include "boot/ota_activity_sink.hpp"
#include "boot/periodic_compose.hpp"
#include "boot/roaming_service.hpp"
#include "boot/safe_slot_arbiter.hpp"
#include "boot/wifi_status.hpp"
#include "boot_shell/esp_wifi_roaming.hpp"
#include "boot_shell/wifi_station.hpp"
#include "composition/battery_update_power.hpp"
#include "recovery_shell/claiming_ota_sink.hpp"
#include "recovery_shell/flash_busy_state.hpp"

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

}  // namespace firmware
