// uses-cert: stamp-file GOLD 5EBB-E19D-91C3-5942
/// @file
/// The bounded wait for a scan.

#include "boot_shell/scan_watch.hpp"

#include "boot_shell/shell_constants.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 5277-7C08-B7FE-CCCA
ScanProgress awaitScan(IScanWatch& scan, core::Delay<core::ms> limit)
{
    for (core::Delay<core::ms> waited{0};
         waited < limit && scan.progress() == ScanProgress::Running;
         waited = waited + kScanPollStep) {
        scan.pause(kScanPollStep);
    }
    const ScanProgress end = scan.progress();
    if (end != ScanProgress::Done) {
        scan.stop();
    }
    return end;
}

}  // namespace boot_shell
