// uses-cert: stamp-file GOLD 23EF-C0F6-0FA2-3784
/// @file
/// Start, bounded wait and give-up of a scan.

#include "setup_ap_shell/radio_scanner.hpp"

#include <expected>

#include "boot_shell/scan_watch.hpp"

namespace setup_ap_shell {

// uses-cert: stamp GOLD 5764-6E09-BD21-5419
RadioScanner::RadioScanner(IEspScanApi& api,
                           boot_shell::ScanTurn& turn) noexcept
    : api_(api), turn_(turn)
{
}

// uses-cert: stamp GOLD 39A8-B584-0ADB-73AC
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

// uses-cert: stamp GOLD 8241-6788-B0EA-A3E7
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
