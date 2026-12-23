// uses-cert: stamp-file GOLD 8206-033F-C719-CE39
/// @file
/// The scan of the radio, bounded in time, one at a time.
#pragma once

#include <semaphore>

#include "setup_ap/scan_driver.hpp"
#include "setup_ap_shell/esp_scan_api.hpp"

namespace setup_ap_shell {

/// Starts a scan, waits for its end and gives it up at the limit: a radio
/// that never answers cannot hold the caller.
// uses-cert: stamp GOLD E95B-2777-67BF-45B1
class RadioScanner final : public setup_ap::IScanDriver {
public:
    /// The seam must outlive the scanner.
    explicit RadioScanner(IEspScanApi& api) noexcept;

    /// The nodes heard; Busy while the turn is taken, Timeout past limit.
    [[nodiscard]] setup_ap::ScanRecords scanAll(
        core::Delay<core::ms> limit) override;

    /// The turn of the radio: whoever else scans holds it meanwhile, and
    /// this scanner answers Busy.
    [[nodiscard]] std::binary_semaphore& scanTurn() noexcept;

private:
    [[nodiscard]] setup_ap::ScanRecords scanInTurn(
        core::Delay<core::ms> limit);
    void awaitEnd(core::Delay<core::ms> limit);

    IEspScanApi& api_;
    std::binary_semaphore turn_{1};
};

}  // namespace setup_ap_shell
