// uses-cert: stamp-file GOLD 24C9-8193-B871-338B
/// @file
/// The calibration of the crystal as a job of the radio task.
#pragma once

#include <cstddef>
#include <optional>

#include "core/quantity.hpp"
#include "radio/crystal_box.hpp"
#include "radio/crystal_job_types.hpp"
#include "radio/crystal_settings.hpp"
#include "radio/radio_desk.hpp"
#include "radio/scan_job.hpp"
#include "radio/station_turns.hpp"

namespace radio {

/// What the crystal job works with besides the context. Both must outlive
/// the job.
// uses-cert: stamp GOLD 233C-44D8-64CF-DD88
struct CrystalJobParts {
    /// The values in use; the job never changes them.
    CrystalSettings& settings;
    /// Where the job publishes what it found.
    CrystalBox& findings;
};

/// Where a crystal job stands.
// uses-cert: stamp GOLD 51C4-CF12-41AA-45DB
struct CrystalCourse {
    /// The error of the first station, once measured with a second to go.
    std::optional<core::Deviation<core::ppm>> first{};
    /// Stations measured.
    std::size_t stations = 0;
};

/// The measure of today in turns (StationTurns): the error of one station,
/// or the mean of two that agree, and the values that correct it with the
/// values in use (proposalOf). It stores nothing and changes no value: the
/// proposal is published in the box. The runner mutes the radio and gives
/// back what played.
// uses-cert: stamp GOLD BB2C-46C4-553B-D1D9
class CrystalJob final : public IScanJob {
public:
    /// The context and the parts must outlive the job; the request holds
    /// the stations.
    CrystalJob(const ScanContext& context, const CrystalJobParts& parts,
               const ScanRequest& request) noexcept;

    /// See the interface.
    [[nodiscard]] StepStatus step() override;

    /// A cancel: the box says Cancelled.
    void abort() noexcept override;

    /// See the interface.
    [[nodiscard]] ScanTally tally() const noexcept override;

private:
    /// Goes on with the second station, or proposes.
    [[nodiscard]] StepStatus measured(core::Deviation<core::ppm> offset);

    /// Publishes the proposal of the error.
    [[nodiscard]] StepStatus propose(core::Deviation<core::ppm> measured);

    /// Publishes why there is no proposal.
    [[nodiscard]] StepStatus fail(XtalError error);

    ScanContext context_;
    CrystalJobParts parts_;
    ScanBudget budget_;
    CrystalJobRequest request_;
    RadioDesk desk_;
    StationTurns turns_;
    CrystalCourse course_{};
};

}  // namespace radio
