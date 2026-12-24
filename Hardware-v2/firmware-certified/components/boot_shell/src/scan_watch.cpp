// uses-cert: stamp-file GOLD 9884-4A61-62D4-E241
/// @file
/// The bounded wait for a scan.

#include "boot_shell/scan_watch.hpp"

#include "boot_shell/shell_constants.hpp"

namespace boot_shell {

namespace {

/// Waits for the end of the scan of the turn, at most for the limit.
// uses-cert: stamp GOLD 9ECE-FC6F-34D4-8DD3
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
// uses-cert: stamp GOLD F29F-624D-0E2E-A622
void drain(IScanWatch& scan, ScanTurn& turn, TurnNumber number)
{
    scan.stop();
    if (waitForEnd(scan, turn, number, kScanDrainLimit) ==
        ScanProgress::Running) {
        turn.oweEnd();
    }
}

}  // namespace

// uses-cert: stamp GOLD 1293-5F49-F5CF-8BB5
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
