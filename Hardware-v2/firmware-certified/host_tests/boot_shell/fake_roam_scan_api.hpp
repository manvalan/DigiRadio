// uses-cert: stamp-file GOLD 87F8-516F-3966-E9EB
/// @file
/// A radio for the scan of the roaming, as the test decides.
#pragma once

#include <functional>
#include <vector>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/esp_result.hpp"
#include "boot_shell/roam_scanner.hpp"
#include "roam_test_constants.hpp"

namespace boot_shell_test {

/// Everything the tests set and read on the fake radio.
// uses-cert: stamp GOLD 4744-7D0B-60CC-4C34
struct RoamRadioState {
    /// How the scan ends after kRoamScanPauses waits.
    boot_shell::ScanProgress end = boot_shell::ScanProgress::Done;
    /// Code returned by the start.
    boot_shell::EspCode startCode = boot_shell::kEspOk;
    /// Run at each wait, while the scan holds the turn.
    std::function<void()> meanwhile = [] {};
    /// Scans started.
    int starts = 0;
    /// Scans given up.
    int stops = 0;
    /// Waits of the last scan.
    int pauses = 0;
};

/// Radio seam backed by a RoamRadioState.
// uses-cert: stamp GOLD AD6A-D99A-4098-A4BE
class FakeRoamScanApi final : public boot_shell::IEspRoamScanApi {
public:
    /// The state the test sets and reads.
    RoamRadioState state;

    /// Counts the scan and answers the state's code.
    // uses-cert: stamp GOLD 4861-2486-E478-316A
    boot_shell::EspResult<void> start() override
    {
        ++state.starts;
        state.pauses = 0;
        return boot_shell::statusOf(state.startCode);
    }

    /// Running until enough waits have passed.
    // uses-cert: stamp GOLD 1CA9-260E-3E65-3E54
    boot_shell::ScanProgress progress() const override
    {
        return state.pauses < roam_test::kScanPauses
                   ? boot_shell::ScanProgress::Running
                   : state.end;
    }

    /// Counts one wait and runs what happens meanwhile.
    // uses-cert: stamp GOLD CACD-BC41-646D-FAB1
    void pause(core::Delay<core::ms> /*step*/) override
    {
        ++state.pauses;
        state.meanwhile();
    }

    /// Counts one give-up.
    // uses-cert: stamp GOLD 44A9-1C9A-CAB1-E686
    void stop() override { ++state.stops; }

    /// One node.
    // uses-cert: stamp GOLD D578-3D76-C956-1A67
    boot_shell::EspResult<std::vector<boot::ApCandidate>> records() override
    {
        return std::vector<boot::ApCandidate>{boot::ApCandidate{
            roam_test::kFirst, roam_test::kBest, roam_test::kChannel}};
    }
};

}  // namespace boot_shell_test
