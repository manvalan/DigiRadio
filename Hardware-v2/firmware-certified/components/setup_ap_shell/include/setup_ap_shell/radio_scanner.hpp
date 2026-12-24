// uses-cert: stamp-file GOLD BEDF-6EAB-EEDC-4823
/// @file
/// The scan of the radio, bounded in time, one at a time.
#pragma once

#include "boot_shell/scan_turn.hpp"
#include "setup_ap/scan_driver.hpp"
#include "setup_ap_shell/esp_scan_api.hpp"

namespace setup_ap_shell {

/// Starts a scan, waits for its end and gives it up at the limit: a radio
/// that never answers cannot hold the caller.
// uses-cert: stamp GOLD 2B5E-2170-7C10-B6E2
class RadioScanner final : public setup_ap::IScanDriver {
public:
    /// The seam and the turn of the radio scan must outlive the scanner.
    /// Whoever else scans holds the turn meanwhile.
    RadioScanner(IEspScanApi& api, boot_shell::ScanTurn& turn) noexcept;

    /// The nodes heard; Busy while the turn is taken, Timeout past limit.
    [[nodiscard]] setup_ap::ScanRecords scanAll(
        core::Delay<core::ms> limit) override;

private:
    [[nodiscard]] setup_ap::ScanRecords scanInTurn(
        boot_shell::TurnNumber number, core::Delay<core::ms> limit);

    IEspScanApi& api_;
    boot_shell::ScanTurn& turn_;
};

}  // namespace setup_ap_shell
