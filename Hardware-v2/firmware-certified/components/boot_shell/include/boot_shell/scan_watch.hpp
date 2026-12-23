// uses-cert: stamp-file GOLD 9512-5EC7-180C-DE6F
/// @file
/// The bounded wait for a scan that was started and runs on its own. Shared
/// by every user of the radio scan.
#pragma once

#include "boot_shell/scan_turn.hpp"
#include "core/quantity.hpp"

namespace boot_shell {

/// What a waiting caller needs of a running scan.
// uses-cert: stamp GOLD 520E-333F-6385-3250
class IScanWatch {
public:
    /// Lets the concrete seam release its resources.
    virtual ~IScanWatch() = default;

    /// Lets the radio listen for one step.
    virtual void pause(core::Delay<core::ms> step) = 0;

    /// Asks the radio to give the scan up; its end is still announced.
    virtual void stop() = 0;

    /// Frees what a scan that was not read has found.
    virtual void forget() = 0;
};

/// Waits in short steps for the end of the scan of the turn, never past the
/// limit. A scan that is not done by then is stopped and its end is waited
/// for kScanDrainLimit at most, so that the turn is given back with no end
/// on the way. The answer is where it stood at the limit: Running means that
/// the limit passed.
[[nodiscard]] ScanProgress awaitScan(IScanWatch& scan, ScanTurn& turn,
                                     TurnNumber number,
                                     core::Delay<core::ms> limit);

}  // namespace boot_shell
