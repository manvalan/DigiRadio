// uses-cert: stamp-file GOLD AD90-F102-E87A-6F5A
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
// uses-cert: stamp GOLD 5B67-FCB1-1115-6F9F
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
    /// Waits after the stop before its end is announced; 0 is never.
    int closesAfter = 0;
};

/// Radio seam backed by a RoamRadioState.
// uses-cert: stamp GOLD F30B-BF6F-5EBD-70C4
class FakeRoamScanApi final : public boot_shell::IEspRoamScanApi {
public:
    /// Announces its ends to the turn, as the driver's event would.
    // uses-cert: stamp GOLD 33E7-C54B-EAC8-14EF
    explicit FakeRoamScanApi(boot_shell::ScanTurn& turn) noexcept
        : turn_(turn)
    {
    }

    /// The state the test sets and reads.
    RoamRadioState state;

    /// Counts the scan and answers the state's code.
    // uses-cert: stamp GOLD BF95-AE15-1677-B565
    boot_shell::EspResult<void> start() override
    {
        ++state.starts;
        state.pauses = 0;
        return boot_shell::statusOf(state.startCode);
    }

    /// Counts one wait, announces the ends that are due and runs what
    /// happens meanwhile.
    // uses-cert: stamp GOLD F01D-7030-D6F9-73C7
    void pause(core::Delay<core::ms> /*step*/) override
    {
        announceDue(++state.pauses);
        state.meanwhile();
    }

    /// Counts one give-up and starts the wait for its end.
    // uses-cert: stamp GOLD B280-D74A-5138-D529
    void stop() override
    {
        ++state.stops;
        closing_ = state.closesAfter;
    }

    /// Counts one list freed.
    // uses-cert: stamp GOLD 4640-50BB-9A27-EB79
    void forget() override { ++forgets_; }

    /// Lists freed without being read.
    // uses-cert: stamp GOLD 242E-AD02-24A1-6322
    [[nodiscard]] int forgets() const { return forgets_; }

    /// One node.
    // uses-cert: stamp GOLD 6226-8F01-B1B4-41EE
    boot_shell::EspResult<std::vector<boot::ApCandidate>> records() override
    {
        return std::vector<boot::ApCandidate>{boot::ApCandidate{
            roam_test::kFirst, roam_test::kBest, roam_test::kChannel}};
    }

private:
    // uses-cert: stamp GOLD B723-95D6-BB16-B9CD
    void announceDue(int waits)
    {
        if (waits == roam_test::kScanPauses &&
            state.end != boot_shell::ScanProgress::Running) {
            turn_.announceEnd(state.end);
        }
        if (closing_ > 0 && --closing_ == 0) {
            turn_.announceEnd(boot_shell::ScanProgress::Failed);
        }
    }

    boot_shell::ScanTurn& turn_;
    /// Waits left before the end of the stopped scan.
    int closing_{0};
    int forgets_{0};
};

}  // namespace boot_shell_test
