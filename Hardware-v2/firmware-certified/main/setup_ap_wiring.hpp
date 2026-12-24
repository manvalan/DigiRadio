// uses-cert: stamp-file GOLD 1144-75AA-C1AF-2B96
/// @file
/// Composition of the setup access point and of the work of the Wi-Fi task
/// that it joins.
#pragma once

#include "boot/periodic_compose.hpp"
#include "boot/safe_network_mirror_job.hpp"
#include "boot_shell/idf_ap_record_api.hpp"
#include "boot_shell/idf_linked_network.hpp"
#include "boot_shell/idf_nvs_text_writer.hpp"
#include "boot_shell/nvs_safe_network_mirror.hpp"
#include "setup_ap/access_point_controller.hpp"
#include "setup_ap/board_ap_config.hpp"
#include "setup_ap/dormant_periodic.hpp"
#include "setup_ap_shell/idf_soft_ap_api.hpp"
#include "setup_ap_shell/soft_access_point.hpp"

namespace firmware {

struct Link;
struct Maintenance;
struct Persistence;
struct Roaming;

/// What the Wi-Fi task is composed over. All of them must outlive it.
// uses-cert: stamp GOLD 69DB-1A4A-3B1F-9176
struct WifiWorkParts {
    /// The station, whose radio the access point shares.
    Link& link;
    /// Saved credentials, access point secret and the cell of its state.
    Maintenance& maintenance;
    /// Roaming, and whether an update is being received.
    Roaming& roaming;
    /// The reader of the safe network.
    Persistence& persistence;
    /// The NVS the copy of the network is written to.
    boot_shell::IEspNvsApi& nvs;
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

/// The copy of the proven network into the safe namespace.
// uses-cert: stamp GOLD 3491-F4E1-DB2A-ECC3
struct SafeCopySide {
    /// Builds it over the station, the safe reader and the status cell.
    explicit SafeCopySide(const WifiWorkParts& parts);

    /// The access point record of the station, read by the link alone.
    boot_shell::IdfApRecordApi apRecord;
    /// The network the station is associated with.
    boot_shell::IdfLinkedNetwork link{apRecord};
    /// Store of a text of ESP-IDF, given to the mirror alone.
    boot_shell::IdfNvsTextWriter writer;
    /// The only writer of the safe namespace.
    boot_shell::NvsSafeNetworkMirror mirror;
    /// Copies once the link has held.
    boot::SafeNetworkMirrorJob job;
};

/// What the Wi-Fi task runs: the join with saved credentials, then the
/// station and the roaming, then the copy, then the access point.
// uses-cert: stamp GOLD 4EA3-95E8-8469-CAAF
struct WifiWork {
    /// Builds the access point and orders the works.
    explicit WifiWork(const WifiWorkParts& parts);

    /// The join with saved credentials, then the station and the roaming.
    boot::PeriodicPair joining;
    /// The copy of the proven network.
    SafeCopySide safeCopy;
    /// The join, the station and the roaming, then the copy.
    boot::PeriodicPair station{joining, safeCopy.job};
    /// The setup access point.
    SetupApSide setup;
    /// Both, in this order.
    boot::PeriodicPair all{station, setup.gate};
};

}  // namespace firmware
