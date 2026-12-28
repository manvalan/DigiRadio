// uses-cert: stamp-file GOLD E750-FF19-574B-2BB0
/// @file
/// The crystal job of the radio as the HTTP port answers it.
#pragma once

#include <expected>
#include <optional>

#include "api/crystal_job_views.hpp"
#include "api/job_failure.hpp"
#include "radio/calibration_outcome.hpp"
#include "radio/crystal_box.hpp"
#include "radio/crystal_job_types.hpp"
#include "radio/crystal_resolver.hpp"
#include "radio/scan_ports.hpp"

namespace radio_api {

/// The radio request of a job; InvalidValue for a station outside the FM
/// band.
[[nodiscard]] std::expected<radio::CrystalJobRequest, api::JobFailure>
crystalRequestOf(const api::CrystalJobRequest& request);

/// The proposal of a crystal job that ended complete with one.
[[nodiscard]] std::optional<radio::CrystalProposal> endedProposalOf(
    const radio::ScanReport& report, const radio::CrystalFindings& findings);

/// The proposal that may be applied: one of a complete job, measured on
/// the values still in use. An apply or a factory since makes it stale.
[[nodiscard]] std::optional<radio::CrystalProposal> completeProposalOf(
    const radio::ScanReport& report, const radio::CrystalFindings& findings,
    const radio::PowerUpParams& inUse);

/// The view of the last report: Idle when it is not a crystal job. A job
/// that failed without an error of its own was dropped by an update or
/// the standby: Cancelled.
[[nodiscard]] api::CrystalJobView crystalJobViewOf(
    const radio::ScanReport& report, const radio::CrystalFindings& findings,
    const radio::ResolvedCrystal& inUse);

/// The values in use and their origin.
[[nodiscard]] api::CrystalInUseView crystalInUseOf(
    const radio::ResolvedCrystal& resolved);

}  // namespace radio_api
