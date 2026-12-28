// uses-cert: stamp-file GOLD E3E2-9634-BB21-2B9B
/// @file
/// A crystal job on the service of a calibration rig, given turn by turn.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "calibration_rig.hpp"
#include "crystal_job_test_constants.hpp"
#include "radio/scan_types.hpp"

namespace radio_test {

/// The request of a crystal job without the search, as the measure of
/// today, on the first station, and the second when given.
// uses-cert: stamp GOLD D5B3-D833-25DD-4F4B
inline radio::ScanRequest crystalJob(
    std::optional<radio::FmFrequency> second = std::nullopt)
{
    return {.kind = radio::ScanKind::Crystal,
            .band = radio::Band::Fm,
            .budget = kCrystalJobBudget,
            .targets = {.crystal = radio::CrystalJobRequest{
                            station(kFirstStationKhz), second,
                            radio::TrimChoice::Keep}}};
}

/// The request of a crystal job with the search, on the first station.
// uses-cert: stamp GOLD EFCA-35B5-0F06-180F
inline radio::ScanRequest searchJob()
{
    radio::ScanRequest request = crystalJob();
    request.targets.crystal->trim = radio::TrimChoice::Search;
    return request;
}

/// A calibration rig that starts jobs and gives them turns.
// uses-cert: stamp GOLD 6487-86A0-10FC-FBC0
struct CrystalJobRig : CalibrationRig {
    /// Starts the job.
    // uses-cert: stamp GOLD 05FF-3991-C4DE-3E2F
    radio::RadioStatus start(const radio::ScanRequest& request)
    {
        return run(radio::command::StartScan{request}).outcome;
    }

    /// Gives at most this many turns while the job runs; the turns given.
    // uses-cert: stamp GOLD 0A9A-4ECB-5A02-5DEC
    std::size_t turns(std::size_t most)
    {
        std::size_t given = 0;
        for (; given < most && isRunning(); ++given) {
            static_cast<void>(run(radio::command::AdvanceScan{}));
        }
        return given;
    }

    /// Gives turns until the job ends; the longest wait of one turn in ms.
    // uses-cert: stamp GOLD 44FD-3F76-5D55-E6E5
    std::int64_t longestTurnWait()
    {
        std::int64_t longest = 0;
        for (std::size_t given = 0;
             given < kCrystalJobTurns && isRunning(); ++given) {
            const std::int64_t before = waitedMs();
            static_cast<void>(run(radio::command::AdvanceScan{}));
            longest = std::max(longest, waitedMs() - before);
        }
        return longest;
    }

    /// Whether the job runs.
    // uses-cert: stamp GOLD AD1F-405D-092A-07F3
    [[nodiscard]] bool isRunning() const
    {
        return service.scanActivity() == radio::ScanActivity::Running;
    }

    /// Every wait so far, in ms.
    // uses-cert: stamp GOLD 1631-6347-FF60-4080
    [[nodiscard]] std::int64_t waitedMs() const
    {
        std::int64_t sum = 0;
        for (const Event& each : bench.journal) {
            sum += each.step == Step::Wait ? each.value : 0;
        }
        return sum;
    }

    /// What the job found.
    // uses-cert: stamp GOLD CC9F-E1C1-3FDB-8952
    [[nodiscard]] radio::CrystalFindings findings() const
    {
        return seams.scans.crystal.findings();
    }

    /// The published report.
    // uses-cert: stamp GOLD BA83-FC1F-E0C6-E556
    [[nodiscard]] radio::ScanReport report() const
    {
        return seams.scans.box.report();
    }
};

}  // namespace radio_test
