// uses-cert: stamp-file GOLD BD1E-7D3F-6A6A-8573
/// @file
/// Start, bounded wait and give-up of a scan.

#include "setup_ap_shell/radio_scanner.hpp"

#include <expected>

#include "setup_ap_shell/scan_shell_constants.hpp"

namespace setup_ap_shell {

// uses-cert: stamp GOLD 34A6-E059-2350-FA78
RadioScanner::RadioScanner(IEspScanApi& api) noexcept : api_(api) {}

// uses-cert: stamp GOLD 9EEC-F997-25E3-A34A
setup_ap::ScanRecords RadioScanner::scanAll(core::Delay<core::ms> limit)
{
    if (!turn_.try_acquire()) {
        return std::unexpected(setup_ap::ScanError::Busy);
    }
    auto records = scanInTurn(limit);
    turn_.release();
    return records;
}

// uses-cert: stamp GOLD 20F6-6870-6F77-74E2
std::binary_semaphore& RadioScanner::scanTurn() noexcept { return turn_; }

// uses-cert: stamp GOLD 9CAB-A384-0AC5-0AD6
setup_ap::ScanRecords RadioScanner::scanInTurn(core::Delay<core::ms> limit)
{
    if (const auto started = api_.start(); !started) {
        return std::unexpected(started.error());
    }
    awaitEnd(limit);
    const ScanProgress end = api_.progress();
    if (end == ScanProgress::Done) {
        return api_.records();
    }
    api_.stop();
    return std::unexpected(end == ScanProgress::Running
                               ? setup_ap::ScanError::Timeout
                               : setup_ap::ScanError::Radio);
}

// uses-cert: stamp GOLD 87B4-5498-80C6-AAE6
void RadioScanner::awaitEnd(core::Delay<core::ms> limit)
{
    for (core::Delay<core::ms> waited{0};
         waited < limit && api_.progress() == ScanProgress::Running;
         waited = waited + kScanPollStep) {
        api_.pause(kScanPollStep);
    }
}

}  // namespace setup_ap_shell
