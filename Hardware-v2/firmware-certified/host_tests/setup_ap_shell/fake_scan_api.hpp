// uses-cert: stamp-file GOLD 8577-A79F-A34A-281C
/// @file
/// A radio that finishes, fails or never ends, as the test decides.
#pragma once

#include <cstddef>
#include <expected>

#include "scan_api_test_constants.hpp"
#include "setup_ap_shell/esp_scan_api.hpp"

namespace setup_ap_shell_test {

/// Plays the radio and counts what it is asked.
// uses-cert: stamp GOLD E74E-A442-6E78-F927
class FakeScanApi final : public setup_ap_shell::IEspScanApi {
public:
    /// The scan ends this way after kPausesOfAScan waits.
    // uses-cert: stamp GOLD E577-3C36-8C13-C40D
    void endsAs(setup_ap_shell::ScanProgress end) { end_ = end; }

    /// The driver refuses to start.
    // uses-cert: stamp GOLD 6BC3-66C9-7D38-8E9B
    void refuses(setup_ap::ScanError cause)
    {
        refusal_ = std::unexpected(cause);
    }

    /// Scans started.
    // uses-cert: stamp GOLD C0BA-63F5-8E8A-FACE
    [[nodiscard]] std::size_t starts() const { return starts_; }

    /// Scans given up.
    // uses-cert: stamp GOLD 62F8-F957-28A4-3D0D
    [[nodiscard]] std::size_t stops() const { return stops_; }

    /// Waits of the last scan.
    // uses-cert: stamp GOLD 56B5-E156-0DB7-D86B
    [[nodiscard]] std::size_t pauses() const { return pauses_; }

    /// Counts the scan and answers as told.
    // uses-cert: stamp GOLD 7FF9-07C7-BAC8-6A70
    std::expected<void, setup_ap::ScanError> start() override
    {
        note();
        return refusal_;
    }

    /// Running until enough waits have passed.
    // uses-cert: stamp GOLD 5B42-FD90-5D74-C73F
    setup_ap_shell::ScanProgress progress() const override
    {
        return pauses_ < kPausesOfAScan
                   ? setup_ap_shell::ScanProgress::Running
                   : end_;
    }

    /// Counts one wait.
    // uses-cert: stamp GOLD A721-3B51-C078-3B63
    void pause(core::Delay<core::ms> /*step*/) override { ++pauses_; }

    /// Counts one give-up.
    // uses-cert: stamp GOLD 71BF-8690-C9E3-73F1
    void stop() override { ++stops_; }

    /// No node: only the flow is tested.
    // uses-cert: stamp GOLD BAC6-8327-1BCD-C77D
    setup_ap::ScanRecords records() override
    {
        return std::vector<api::WifiNetworkView>{};
    }

private:
    // uses-cert: stamp GOLD EF38-A5E5-9AD3-B41D
    void note()
    {
        ++starts_;
        pauses_ = 0;
    }

    setup_ap_shell::ScanProgress end_{setup_ap_shell::ScanProgress::Done};
    std::expected<void, setup_ap::ScanError> refusal_{};
    std::size_t starts_{0};
    std::size_t stops_{0};
    std::size_t pauses_{0};
};

}  // namespace setup_ap_shell_test
