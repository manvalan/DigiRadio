// uses-cert: stamp-file GOLD 2E57-5CA1-A534-9268
/// @file
/// Between the calibration views of the HTTP layer and the radio values.
#pragma once

#include <expected>

#include "api/calibration_control.hpp"
#include "api/calibration_views.hpp"
#include "radio/calibration_command.hpp"
#include "radio/calibration_outcome.hpp"

namespace radio_api {

/// The measure command of a request; Rejected for a frequency outside the
/// FM band.
[[nodiscard]] std::expected<radio::command::MeasureCrystal,
                            api::CalibrationFailure>
measureCommandOf(const api::CrystalMeasureRequest& request);

/// The apply command of a change; Rejected for a crystal frequency the chip
/// does not accept.
[[nodiscard]] std::expected<radio::command::ApplyCrystal,
                            api::CalibrationFailure>
applyCommandOf(const api::CrystalChange& change);

/// The port failure of a calibration error.
[[nodiscard]] api::CalibrationFailure calibrationFailureOf(
    radio::XtalError error) noexcept;

/// The view of a proposal.
[[nodiscard]] api::CrystalProposalView proposalViewOf(
    const radio::CrystalProposal& proposal);

/// The view of a report.
[[nodiscard]] api::CrystalAppliedView appliedViewOf(
    const radio::ApplyReport& report);

}  // namespace radio_api
