// uses-cert: stamp-file GOLD 7588-C3F1-19C1-D408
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
// uses-cert: stamp GOLD A425-6CBC-26D0-5553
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
// uses-cert: stamp GOLD E479-53AA-6544-EB93
class FakeRoamScanApi final : public boot_shell::IEspRoamScanApi {
public:
    /// Announces its ends to the turn, as the driver's event would.
    // uses-cert: stamp GOLD C0DD-0BFB-A2A7-8FD1
    explicit FakeRoamScanApi(boot_shell::ScanTurn& turn) noexcept
        : turn_(turn)
    {
    }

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

    /// Counts one wait, announces the ends that are due and runs what
    /// happens meanwhile.
    // uses-cert: stamp GOLD BA5F-BB28-9CC0-2820
    void pause(core::Delay<core::ms> /*step*/) override
    {
        announceDue(++state.pauses);
        state.meanwhile();
    }

    /// Counts one give-up and starts the wait for its end.
    // uses-cert: stamp GOLD 6785-D6F0-8EF7-3271
    void stop() override
    {
        ++state.stops;
        closing_ = state.closesAfter;
    }

    /// Counts one list freed.
    // uses-cert: stamp GOLD F447-7CAE-3947-BC13
    void forget() override { ++forgets_; }

    /// Lists freed without being read.
    // uses-cert: stamp GOLD 8E44-C713-D933-01C1
    [[nodiscard]] int forgets() const { return forgets_; }

    /// One node.
    // uses-cert: stamp GOLD D578-3D76-C956-1A67
    boot_shell::EspResult<std::vector<boot::ApCandidate>> records() override
    {
        return std::vector<boot::ApCandidate>{boot::ApCandidate{
            roam_test::kFirst, roam_test::kBest, roam_test::kChannel}};
    }

private:
    // uses-cert: stamp GOLD 7AB2-15B2-22DB-BACB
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
