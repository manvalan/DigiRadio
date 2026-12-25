// uses-cert: stamp-file GOLD 95EC-00A1-EB20-384E
/// @file
/// Composition of the choice among the saved networks while offline.
#pragma once

#include "boot_shell/idf_roam_scan_api.hpp"
#include "boot_shell/roam_scanner.hpp"
#include "boot_shell/saved_network_scan.hpp"
#include "dsp_ports/radio_quiet_gate.hpp"

namespace firmware {

struct WifiWorkParts;

/// The scan by name for each saved network, which the station asks before a
/// retry, and the gate that keeps it off while the board is busy.
// uses-cert: stamp GOLD E340-6DB7-0687-BA0A
struct SavedNetworkSide {
    /// Builds it over the shared scan, the saved networks and the update
    /// state, and gives the station its plan.
    explicit SavedNetworkSide(const WifiWorkParts& parts);

    /// Scan calls of ESP-IDF, by name.
    boot_shell::IdfRoamScanApi radio;
    /// Takes the turn of the radio for each scan.
    boot_shell::RoamScanner scanner;
    /// Refuses a scan during an update or a hold of the sound.
    dsp_ports::RadioQuietGate quiet;
    /// What the station asks.
    boot_shell::SavedNetworkScan scan;
};

}  // namespace firmware
