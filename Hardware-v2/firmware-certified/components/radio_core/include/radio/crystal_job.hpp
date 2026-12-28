// uses-cert: stamp-file GOLD E257-27A1-7219-7249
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
#include "radio/trim_search.hpp"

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
// uses-cert: stamp GOLD CB5A-CB99-1496-C1A8
struct CrystalCourse {
    /// The CTUN tried and the one that won.
    TrimSearch search;
    /// Whether the chip runs with the values the next station needs.
    bool booted = false;
    /// The error of the first station, once measured with a second to go.
    std::optional<core::Deviation<core::ppm>> first{};
    /// Stations of the XTAL_FREQ phase measured.
    std::size_t stations = 0;
};

/// The calibration of the crystal in turns (StationTurns). With the search,
/// the chip boots with each CTUN of TrimSearch and the error of the first
/// station is published as a point; the XTAL_FREQ phase then boots with the
/// winner. That phase is the measure of today: the error of one station, or
/// the mean of two that agree, and the values that correct it (proposalOf).
/// Only the boot of a trial sees its values: those in use never change, and
/// a job that booted a trial holds the chip in reset at its end, so that
/// what played comes back with them. It stores nothing; the proposal is
/// published in the box. The runner mutes the radio and gives back what
/// played; the job mutes again after each of its boots.
// uses-cert: stamp GOLD FF54-EE00-66F5-2DBE
class CrystalJob final : public IScanJob {
public:
    /// The context and the parts must outlive the job; the request holds
    /// the stations.
    CrystalJob(const ScanContext& context, const CrystalJobParts& parts,
               const ScanRequest& request) noexcept;

    /// See the interface.
    [[nodiscard]] StepStatus step() override;

    /// A cancel: the box says Cancelled, and a chip booted with a trial is
    /// held in reset.
    void abort() noexcept override;

    /// See the interface.
    [[nodiscard]] ScanTally tally() const noexcept override;

private:
    /// Boots with the values of the next station, mutes, and tunes it.
    [[nodiscard]] StepStatus boot();

    /// Holds the chip in reset and boots FM with the values; those in use
    /// are back before it returns.
    [[nodiscard]] RadioStatus bootWith(const PowerUpParams& values);

    /// Notes the error of a trial; the next one, or the XTAL_FREQ phase.
    [[nodiscard]] StepStatus tried(core::Deviation<core::ppm> offset);

    /// Goes on with the second station, or proposes.
    [[nodiscard]] StepStatus measured(core::Deviation<core::ppm> offset);

    /// Publishes the proposal of the error.
    [[nodiscard]] StepStatus propose(core::Deviation<core::ppm> measured);

    /// Publishes why there is no proposal, and ends.
    [[nodiscard]] StepStatus fail(XtalError error);

    /// Holds a chip booted with a trial in reset, and ends.
    [[nodiscard]] StepStatus finish(ScanStep step);

    /// The values in use with the CTUN of the trial, or of the winner.
    [[nodiscard]] PowerUpParams nextValues() const noexcept;

    ScanContext context_;
    CrystalJobParts parts_;
    ScanBudget budget_;
    CrystalJobRequest request_;
    RadioDesk desk_;
    StationTurns turns_;
    CrystalCourse course_;
};

}  // namespace radio
