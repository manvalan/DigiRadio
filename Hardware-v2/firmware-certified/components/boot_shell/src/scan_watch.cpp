// uses-cert: stamp-file GOLD 9452-9042-A9B9-69E8
/// @file
/// The bounded wait for a scan.

#include "boot_shell/scan_watch.hpp"

#include "boot_shell/shell_constants.hpp"

namespace boot_shell {

namespace {

/// Waits for the end of the scan of the turn, at most for the limit.
// uses-cert: stamp GOLD 1EE8-7CB8-BD62-AE03
ScanProgress waitForEnd(IScanWatch& scan, const ScanTurn& turn,
                        TurnNumber number, core::Delay<core::ms> limit)
{
    for (core::Delay<core::ms> waited{0};
         waited < limit && turn.progress(number) == ScanProgress::Running;
         waited = waited + kScanPollStep) {
        scan.pause(kScanPollStep);
    }
    return turn.progress(number);
}

/// Stops the scan and takes its end, or records that it is owed.
// uses-cert: stamp GOLD 9453-73F6-85D8-7793
void drain(IScanWatch& scan, ScanTurn& turn, TurnNumber number)
{
    scan.stop();
    if (waitForEnd(scan, turn, number, kScanDrainLimit) ==
        ScanProgress::Running) {
        turn.oweEnd();
    }
}

}  // namespace

// uses-cert: stamp GOLD 8EA9-3B40-7428-B9D3
ScanProgress awaitScan(IScanWatch& scan, ScanTurn& turn, TurnNumber number,
                       core::Delay<core::ms> limit)
{
    const ScanProgress end = waitForEnd(scan, turn, number, limit);
    if (end == ScanProgress::Done) {
        return end;
    }
    if (end == ScanProgress::Running) {
        drain(scan, turn, number);
    }
    scan.forget();
    return end;
}

}  // namespace boot_shell
