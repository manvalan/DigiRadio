// uses-cert: stamp-file GOLD A4CB-880C-7725-EA2A
/// @file
/// A radio that finishes, fails or never ends, as the test decides.
#pragma once

#include <cstddef>
#include <expected>

#include "scan_api_test_constants.hpp"
#include "setup_ap_shell/esp_scan_api.hpp"

namespace setup_ap_shell_test {

/// Plays the radio and counts what it is asked.
// uses-cert: stamp GOLD E80E-622F-B71A-5F95
class FakeScanApi final : public setup_ap_shell::IEspScanApi {
public:
    /// Announces its ends to the turn, as the driver's event would.
    // uses-cert: stamp GOLD 21F0-108C-A3AF-9E25
    explicit FakeScanApi(boot_shell::ScanTurn& turn) noexcept : turn_(turn)
    {
    }

    /// The scan ends this way after kPausesOfAScan waits.
    // uses-cert: stamp GOLD A0EA-53E8-D1E5-66C8
    void endsAs(boot_shell::ScanProgress end) { end_ = end; }

    /// The driver refuses to start.
    // uses-cert: stamp GOLD 77DC-8C40-08D5-1A66
    void refuses(setup_ap::ScanError cause)
    {
        refusal_ = std::unexpected(cause);
    }

    /// Scans started.
    // uses-cert: stamp GOLD 4B89-1795-00AA-4911
    [[nodiscard]] std::size_t starts() const { return starts_; }

    /// Scans given up.
    // uses-cert: stamp GOLD 2D77-5CB5-3A59-8CC8
    [[nodiscard]] std::size_t stops() const { return stops_; }

    /// Waits of the last scan.
    // uses-cert: stamp GOLD A7A8-CF78-3E65-D482
    [[nodiscard]] std::size_t pauses() const { return pauses_; }

    /// Counts the scan and answers as told.
    // uses-cert: stamp GOLD 530F-D754-4D21-31FE
    std::expected<void, setup_ap::ScanError> start() override
    {
        note();
        return refusal_;
    }

    /// Counts one wait; the end arrives after kPausesOfAScan of them, and
    /// the end of a stopped scan at the first wait after the stop.
    // uses-cert: stamp GOLD 2E97-BD26-86FF-A926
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
    // uses-cert: stamp GOLD EFFF-2FEF-3938-BA56
    void stop() override
    {
        ++stops_;
        stopping_ = true;
    }

    /// Nothing to free.
    // uses-cert: stamp GOLD 4959-D1FD-0212-976F
    void forget() override {}

    /// No node: only the flow is tested.
    // uses-cert: stamp GOLD C698-FC33-A19F-5195
    setup_ap::ScanRecords records() override
    {
        return std::vector<api::WifiNetworkView>{};
    }

private:
    // uses-cert: stamp GOLD 9A87-F059-60E9-D878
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
