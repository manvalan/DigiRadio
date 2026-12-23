// uses-cert: stamp-file GOLD 324F-1391-020C-5CE7
/// @file
/// Start, bounded wait and give-up of a scan.

#include "setup_ap_shell/radio_scanner.hpp"

#include <expected>

#include "boot_shell/scan_watch.hpp"

namespace setup_ap_shell {

// uses-cert: stamp GOLD 7209-425C-FB14-71CB
RadioScanner::RadioScanner(IEspScanApi& api,
                           std::binary_semaphore& turn) noexcept
    : api_(api), turn_(turn)
{
}

// uses-cert: stamp GOLD 15D2-AA1F-5E7F-ACF5
setup_ap::ScanRecords RadioScanner::scanAll(core::Delay<core::ms> limit)
{
    if (!turn_.try_acquire()) {
        return std::unexpected(setup_ap::ScanError::Busy);
    }
    auto records = scanInTurn(limit);
    turn_.release();
    return records;
}

// uses-cert: stamp GOLD A268-E3C2-F59F-3969
setup_ap::ScanRecords RadioScanner::scanInTurn(core::Delay<core::ms> limit)
{
    if (const auto started = api_.start(); !started) {
        return std::unexpected(started.error());
    }
    const ScanProgress end = boot_shell::awaitScan(api_, limit);
    if (end == ScanProgress::Done) {
        return api_.records();
    }
    return std::unexpected(end == ScanProgress::Running
                               ? setup_ap::ScanError::Timeout
                               : setup_ap::ScanError::Radio);
}

}  // namespace setup_ap_shell
