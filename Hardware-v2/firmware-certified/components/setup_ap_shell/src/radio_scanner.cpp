// uses-cert: stamp-file GOLD 6C3B-90A4-73C0-4B1C
/// @file
/// Start, bounded wait and give-up of a scan.

#include "setup_ap_shell/radio_scanner.hpp"

#include <expected>

#include "boot_shell/scan_watch.hpp"

namespace setup_ap_shell {

// uses-cert: stamp GOLD 47BC-33E8-CF14-2A1C
RadioScanner::RadioScanner(IEspScanApi& api,
                           boot_shell::ScanTurn& turn) noexcept
    : api_(api), turn_(turn)
{
}

// uses-cert: stamp GOLD D7B2-6DBD-45D3-65B7
setup_ap::ScanRecords RadioScanner::scanAll(core::Delay<core::ms> limit)
{
    const auto number = turn_.tryTake();
    if (!number) {
        return std::unexpected(setup_ap::ScanError::Busy);
    }
    auto records = scanInTurn(*number, limit);
    turn_.release();
    return records;
}

// uses-cert: stamp GOLD 8D8D-3649-410D-CAA3
setup_ap::ScanRecords RadioScanner::scanInTurn(
    boot_shell::TurnNumber number, core::Delay<core::ms> limit)
{
    if (const auto started = api_.start(); !started) {
        return std::unexpected(started.error());
    }
    const boot_shell::ScanProgress end =
        boot_shell::awaitScan(api_, turn_, number, limit);
    if (end == boot_shell::ScanProgress::Done) {
        return api_.records();
    }
    return std::unexpected(end == boot_shell::ScanProgress::Running
                               ? setup_ap::ScanError::Timeout
                               : setup_ap::ScanError::Radio);
}

}  // namespace setup_ap_shell
