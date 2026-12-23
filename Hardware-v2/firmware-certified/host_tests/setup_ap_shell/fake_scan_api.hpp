// uses-cert: stamp-file GOLD 9F6F-8A2E-2BDD-BD21
/// @file
/// A radio that finishes, fails or never ends, as the test decides.
#pragma once

#include <cstddef>
#include <expected>

#include "scan_api_test_constants.hpp"
#include "setup_ap_shell/esp_scan_api.hpp"

namespace setup_ap_shell_test {

/// Plays the radio and counts what it is asked.
// uses-cert: stamp GOLD D7DB-537F-E638-CC84
class FakeScanApi final : public setup_ap_shell::IEspScanApi {
public:
    /// Announces its ends to the turn, as the driver's event would.
    // uses-cert: stamp GOLD A68B-D9B1-788C-A090
    explicit FakeScanApi(boot_shell::ScanTurn& turn) noexcept : turn_(turn)
    {
    }

    /// The scan ends this way after kPausesOfAScan waits.
    // uses-cert: stamp GOLD 2C23-C7A7-A4C9-66F4
    void endsAs(boot_shell::ScanProgress end) { end_ = end; }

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

    /// Counts one wait; the end arrives after kPausesOfAScan of them, and
    /// the end of a stopped scan at the first wait after the stop.
    // uses-cert: stamp GOLD 1F50-AFB7-826A-725B
    void pause(core::Delay<core::ms> /*step*/) override
    {
        ++pauses_;
        if (stopping_) {
            stopping_ = false;
            turn_.announceEnd(boot_shell::ScanProgress::Failed);
        }
        if (pauses_ == kPausesOfAScan &&
            end_ != boot_shell::ScanProgress::Running) {
            turn_.announceEnd(end_);
        }
    }

    /// Counts one give-up.
    // uses-cert: stamp GOLD F851-7CF1-8D32-1CD2
    void stop() override
    {
        ++stops_;
        stopping_ = true;
    }

    /// Nothing to free.
    // uses-cert: stamp GOLD CA69-D95B-3DC9-84B7
    void forget() override {}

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

    boot_shell::ScanTurn& turn_;
    boot_shell::ScanProgress end_{boot_shell::ScanProgress::Done};
    std::expected<void, setup_ap::ScanError> refusal_{};
    std::size_t starts_{0};
    std::size_t stops_{0};
    std::size_t pauses_{0};
    bool stopping_{false};
};

}  // namespace setup_ap_shell_test
