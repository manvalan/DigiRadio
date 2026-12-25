// uses-cert: stamp-file GOLD 99EA-0CDB-42BE-056B
/// @file
/// Composition of the choice among the saved networks while offline.
#pragma once

#include "boot/joined_origin_report.hpp"
#include "boot_shell/idf_roam_scan_api.hpp"
#include "boot_shell/roam_scanner.hpp"
#include "boot_shell/saved_network_scan.hpp"
#include "dsp_ports/radio_quiet_gate.hpp"

namespace firmware {

struct WifiWorkParts;

/// The scan by name for each saved network, which the station asks before a
/// retry, the gate that keeps it off while the board is busy, and the report
/// of where the joined network is stored.
// uses-cert: stamp GOLD E51F-08FD-9588-E49C
struct SavedNetworkSide {
    /// Builds it over the shared scan, the saved networks, the update state
    /// and the association of the station, and gives the station its plan.
    SavedNetworkSide(const WifiWorkParts& parts,
                     const boot::ILinkedNetwork& link);

    /// Scan calls of ESP-IDF, by name.
    boot_shell::IdfRoamScanApi radio;
    /// Takes the turn of the radio for each scan.
    boot_shell::RoamScanner scanner;
    /// Refuses a scan during an update or a hold of the sound.
    dsp_ports::RadioQuietGate quiet;
    /// What the station asks.
    boot_shell::SavedNetworkScan scan;
    /// Publishes where the joined network is stored.
    boot::JoinedOriginReport report;
};

}  // namespace firmware
