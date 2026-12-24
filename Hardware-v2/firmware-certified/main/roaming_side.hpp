// uses-cert: stamp-file GOLD 6FC3-B473-86CF-4749
/// @file
/// Roaming between the nodes of the network, with the update state and the
/// power an update needs.
#pragma once

#include "boot/ota_activity_sink.hpp"
#include "boot/periodic_compose.hpp"
#include "boot/roaming_service.hpp"
#include "boot/wifi_status.hpp"
#include "boot_shell/esp_wifi_roaming.hpp"
#include "boot_shell/wifi_station.hpp"
#include "composition/battery_update_power.hpp"

namespace firmware {

struct RadioSeams;

/// Roaming between the nodes of the network: the update state that it reads,
/// the service and what the Wi-Fi task runs.
// uses-cert: stamp GOLD F1E5-9886-A5D5-FA0F
struct Roaming {
    /// Builds the roaming over the radio seams, the station and the sink of
    /// the firmware image.
    Roaming(RadioSeams& radio, boot_shell::WifiStation& station,
            boot::IOtaSink& sink);

    /// Tells whether an update is being received: wraps the sink.
    boot::OtaActivitySink update;
    /// Whether the battery lets an update start; attached at the start.
    composition::BatteryUpdatePower updatePower;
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
