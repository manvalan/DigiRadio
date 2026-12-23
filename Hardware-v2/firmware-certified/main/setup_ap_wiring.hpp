// uses-cert: stamp-file GOLD C2D9-8E36-1AEC-8FA8
/// @file
/// Composition of the setup access point and of the work of the Wi-Fi task
/// that it joins.
#pragma once

#include "boot/periodic_compose.hpp"
#include "setup_ap/access_point_controller.hpp"
#include "setup_ap/board_ap_config.hpp"
#include "setup_ap/dormant_periodic.hpp"
#include "setup_ap_shell/idf_soft_ap_api.hpp"
#include "setup_ap_shell/soft_access_point.hpp"

namespace firmware {

struct Link;
struct Maintenance;
struct Roaming;

/// What the Wi-Fi task is composed over. All of them must outlive it.
// uses-cert: stamp GOLD 0F31-D91A-F46B-AA2E
struct WifiWorkParts {
    /// The station, whose radio the access point shares.
    Link& link;
    /// Saved credentials, access point secret and the cell of its state.
    Maintenance& maintenance;
    /// Roaming, and whether an update is being received.
    Roaming& roaming;
};

/// The setup access point: the driver, the configuration of this board and
/// the controller that opens and closes it. Dormant until woken.
// uses-cert: stamp GOLD 1017-E5D5-A730-763A
struct SetupApSide {
    /// Builds it over the station, the secret and the state cell.
    explicit SetupApSide(const WifiWorkParts& parts);

    /// Access point calls of ESP-IDF.
    setup_ap_shell::IdfSoftApApi api;
    /// The access point next to the station.
    setup_ap_shell::SoftAccessPoint accessPoint;
    /// Name from the Bluetooth address, passphrase of the board.
    setup_ap::BoardApConfig config;
    /// Opens it without a network and closes it with one.
    setup_ap::AccessPointController controller;
    /// Holds the controller until the boot allows it.
    setup_ap::DormantPeriodic gate{controller};
};

/// What the Wi-Fi task runs: the join with saved credentials, then the
/// station and the roaming, then the access point.
// uses-cert: stamp GOLD 73FD-03D3-7102-7D9A
struct WifiWork {
    /// Builds the access point and orders the works.
    explicit WifiWork(const WifiWorkParts& parts);

    /// The join with saved credentials, then the station and the roaming.
    boot::PeriodicPair joining;
    /// The setup access point.
    SetupApSide setup;
    /// Both, in this order.
    boot::PeriodicPair all{joining, setup.gate};
};

}  // namespace firmware
