// uses-cert: stamp-file GOLD 11EC-C18F-21BD-28B5
/// @file
/// The crystal job of the scan data and of its box as the port answers it.

#include "radio_api/crystal_job_view_map.hpp"

#include <cstdint>
#include <utility>

#include "radio_api/calibration_map.hpp"
#include "radio_api/crystal_job_map_constants.hpp"

namespace radio_api {

namespace {

static_assert(std::to_underlying(api::CrystalOriginView::Factory) ==
                  std::to_underlying(radio::CrystalOrigin::Default),
              "the origins of the port follow those of the resolver");

/// The FM station of a value in kHz; InvalidValue outside the band.
// uses-cert: stamp GOLD 7EBA-3B99-1456-8E25
std::expected<radio::FmFrequency, api::JobFailure> fmOf(
    core::Frequency<core::kHz> khz)
{
    const auto station = radio::FmFrequency::make(khz);
    if (!station) {
        return std::unexpected(api::JobFailure::InvalidValue);
    }
    return *station;
}

/// Why a job failed: what it found, or the error of the radio when a fault
/// ended it before it found anything (a band that did not boot).
// uses-cert: stamp GOLD B808-2B22-12AD-9282
std::optional<radio::XtalError> failureOf(
    const radio::ScanReport& report, const radio::CrystalFindings& findings)
{
    if (findings.error || !report.tally.fault) {
        return findings.error;
    }
    return radio::XtalError::Radio;
}

/// The state of a job that ended without a proposal.
// uses-cert: stamp GOLD A65E-5396-97F9-342A
api::CrystalJobState failedStateOf(std::optional<radio::XtalError> error)
{
    const bool cancelled = !error || *error == radio::XtalError::Cancelled;
    return cancelled ? api::CrystalJobState::Cancelled
                     : api::CrystalJobState::Failed;
}

/// The state of the port.
// uses-cert: stamp GOLD 6E51-2E11-5D3F-5B35
api::CrystalJobState jobStateOf(const radio::ScanReport& report,
                                const radio::CrystalFindings& findings)
{
    if (report.kind != radio::ScanKind::Crystal) {
        return api::CrystalJobState::Idle;
    }
    switch (report.state) {
        case radio::ScanState::Running:
            return api::CrystalJobState::Running;
        case radio::ScanState::Done:
            return api::CrystalJobState::Done;
        case radio::ScanState::Failed:
            return failedStateOf(failureOf(report, findings));
        default:
            return api::CrystalJobState::Idle;
    }
}

/// Why a job that stopped gives no proposal.
// uses-cert: stamp GOLD 5506-8DAA-5085-A0CA
std::optional<api::CrystalJobError> stopOf(
    api::CrystalJobState state, std::optional<radio::XtalError> failure)
{
    if (state == api::CrystalJobState::Cancelled) {
        return api::CrystalJobError::Cancelled;
    }
    if (state == api::CrystalJobState::Failed) {
        return kCrystalJobErrors.at(std::to_underlying(*failure));
    }
    return std::nullopt;
}

/// One capacitor tried.
// uses-cert: stamp GOLD 5B65-0FA2-50CA-34E4
api::TrimPointView trimViewOf(const radio::TrimPoint& point)
{
    return {static_cast<std::uint8_t>(point.trim.value()), point.offset};
}

}  // namespace

// uses-cert: stamp GOLD B76B-93AE-5C94-F40C
std::expected<radio::CrystalJobRequest, api::JobFailure> crystalRequestOf(
    const api::CrystalJobRequest& request)
{
    const auto first = fmOf(request.station);
    if (!first) {
        return std::unexpected(first.error());
    }
    radio::CrystalJobRequest asked{
        .first = *first,
        .trim = request.trim == api::TrimPolicy::Keep
                    ? radio::TrimChoice::Keep
                    : radio::TrimChoice::Search};
    if (!request.second) {
        return asked;
    }
    return fmOf(*request.second).transform([&asked](radio::FmFrequency fm) {
        asked.second = fm;
        return asked;
    });
}

// uses-cert: stamp GOLD F0BA-27F6-43BC-279A
std::optional<radio::CrystalProposal> endedProposalOf(
    const radio::ScanReport& report, const radio::CrystalFindings& findings)
{
    const bool complete =
        report.kind == radio::ScanKind::Crystal &&
        report.state == radio::ScanState::Done &&
        report.completeness == radio::ScanCompleteness::Complete;
    return complete ? findings.proposal : std::nullopt;
}

// uses-cert: stamp GOLD AB8B-3D59-56E7-97F0
std::optional<radio::CrystalProposal> completeProposalOf(
    const radio::ScanReport& report, const radio::CrystalFindings& findings,
    const radio::PowerUpParams& inUse)
{
    if (findings.base != inUse) {
        return std::nullopt;
    }
    return endedProposalOf(report, findings);
}

// uses-cert: stamp GOLD C345-9E34-CB62-099D
api::CrystalJobView crystalJobViewOf(const radio::ScanReport& report,
                                     const radio::CrystalFindings& findings,
                                     const radio::ResolvedCrystal& inUse)
{
    api::CrystalJobView view{.state = jobStateOf(report, findings),
                             .inUse = crystalInUseOf(inUse)};
    if (view.state == api::CrystalJobState::Idle) {
        return view;
    }
    view.progress = report.progress;
    for (std::size_t place = 0; place < findings.trims.size(); ++place) {
        view.points.push_back(trimViewOf(findings.trims.at(place)));
    }
    view.error = stopOf(view.state, failureOf(report, findings));
    if (view.state == api::CrystalJobState::Done) {
        const auto proposal = endedProposalOf(report, findings);
        if (proposal) {
            view.proposal = proposalViewOf(*proposal);
        } else {
            view.error = api::CrystalJobError::Incomplete;
        }
    }
    return view;
}

// uses-cert: stamp GOLD 3624-69E4-AA52-17D2
api::CrystalInUseView crystalInUseOf(const radio::ResolvedCrystal& resolved)
{
    return {changeViewOf(resolved.params),
            static_cast<api::CrystalOriginView>(
                std::to_underlying(resolved.origin))};
}

}  // namespace radio_api
