// uses-cert: stamp-file GOLD 3474-794C-61EA-03AA
/// @file
/// What the services read of the groups built before them.
#pragma once

#include "analog_views/analog_gate_view.hpp"
#include "boot/network_stack_status.hpp"
#include "boot/station_power_save.hpp"
#include "boot/update_power.hpp"
#include "core/restart_pending.hpp"
#include "bt_speaker_side.hpp"
#include "composition/site_read_job.hpp"
#include "power/power_status_cell.hpp"
#include "recovery_wiring.hpp"
#include "svc/speaker_listening.hpp"
#include "system_routes.hpp"

namespace firmware {

/// What the power side takes of the start.
// uses-cert: stamp GOLD 52C4-3093-4ACB-DAC7
struct PowerViews {
    /// Where the power monitor publishes.
    power::PowerStatusCell& status;
    /// Whether the board is about to reboot.
    const core::IRestartPending& restartPending;
    /// The Bluetooth speaker, for the idle switch-off.
    const svc::ISpeakerListening& speaker;
    /// Whether the battery lets the board write: the update and the first
    /// copy of the images to U3 read it.
    const boot::IUpdatePower& updatePower;
    /// The sleep of the Wi-Fi station, which follows VBUS.
    boot::IStationPowerSave& stationSleep;
};

/// What the services read of the start: the network stack, the analog gate
/// and the Bluetooth speaker.
// uses-cert: stamp GOLD 5F48-BA35-D809-271C
struct ServicesViews {
    /// Whether the network stack started.
    const boot::NetworkStackStatusCell& stack;
    /// The view of the analog gate.
    const analog_views::AnalogGateView& analog;
    /// What the system routes of the API take.
    SystemSources system;
    /// The read of the release site, submitted to the long worker.
    composition::SiteReadJob& siteJob;
    /// The Bluetooth speaker, built with the board.
    BtPorts bluetooth;
    /// What the power side takes.
    PowerViews power;
    /// What the installer of the recovery image takes of the start.
    RecoveryViews recovery;
};

}  // namespace firmware
