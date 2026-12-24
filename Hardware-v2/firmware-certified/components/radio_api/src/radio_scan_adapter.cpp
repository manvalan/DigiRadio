// uses-cert: stamp-file GOLD E7E3-ECBF-CF25-704B
/// @file
/// The scan ports over the queue of the radio task.

#include "radio_api/radio_scan_adapter.hpp"

#include <algorithm>

#include "api/scan_constants.hpp"
#include "radio_api/scan_limit_constants.hpp"
#include "radio_api/scan_view_map.hpp"

namespace radio_api {

namespace {

static_assert(api::kMinScanSteps == radio::kScanLimitMin &&
                  api::kMaxScanSteps == radio::kScanLimitMax,
              "the HTTP range and the radio range of the steps must agree");

/// The radio band of a port band.
// uses-cert: stamp GOLD 14D8-6A26-29C5-E421
radio::Band radioBandOf(api::TunerBand band) noexcept
{
    return band == api::TunerBand::Dab ? radio::Band::Dab : radio::Band::Fm;
}

/// Route and budget of a find: the FM one also fits the patience of the app.
// uses-cert: stamp GOLD 99CB-5531-45AC-9EC8
ScanLimits findLimitsOf(api::TunerBand band,
                        core::Delay<core::ms> within) noexcept
{
    if (band == api::TunerBand::Dab) {
        return {within, within - kFindDabMargin};
    }
    const core::Delay<core::ms> route = std::min(within, kFindFmRoute);
    return {route, route - kFindFmMargin};
}

/// The command of a find.
// uses-cert: stamp GOLD D83A-C8FA-8C3D-EAEE
std::expected<radio::ScanRequest, api::PortFailure> findOf(
    const api::ScanRequest& asked, core::Delay<core::ms> budget)
{
    const auto name = radio::StationText::make(asked.name.value());
    if (!name) {
        return std::unexpected(api::PortFailure::Rejected);
    }
    return radio::ScanRequest{
        .kind = radio::ScanKind::Find,
        .band = radioBandOf(asked.band),
        .name = *name,
        .limit = *radio::ScanStepLimit::make(asked.maxSteps.value().value()),
        .budget = budget};
}

/// A scan that ended well.
// uses-cert: stamp GOLD 9C60-73FE-6AEC-6939
std::expected<radio::ScanReport, api::PortFailure> finished(
    const radio::ScanReport& report)
{
    if (report.state != radio::ScanState::Done) {
        return std::unexpected(api::PortFailure::TuneFailed);
    }
    return report;
}

/// The stations of a band scan that ended.
// uses-cert: stamp GOLD 52FD-B3BB-B2F9-AE40
api::BandScanView listsOf(const radio::IScanSource& source,
                          const radio::ScanReport& report)
{
    const bool whole =
        report.completeness == radio::ScanCompleteness::Complete;
    return {.fm = fmHitsOf(source),
            .dab = dabHitsOf(source),
            .completeness = whole ? api::ScanCompleteness::Complete
                                  : api::ScanCompleteness::Incomplete};
}

}  // namespace

// uses-cert: stamp GOLD 2D9D-29A6-1755-97D5
RadioScanAdapter::RadioScanAdapter(
    ScanCall& scans, const radio::IAnalogState& analog) noexcept
    : scans_(scans), analog_(analog)
{
}

std::expected<api::ScanOutcome, api::PortFailure>
// uses-cert: stamp GOLD EA40-4FA9-1703-AEC6
RadioScanAdapter::scanStation(const api::ScanRequest& request,
                              core::Delay<core::ms> within)
{
    const ScanLimits limits = findLimitsOf(request.band, within);
    return findOf(request, limits.budget)
        .and_then([&](const radio::ScanRequest& find) {
            return scans_.run(find, limits.route);
        })
        .and_then(finished)
        .transform([&](const radio::ScanReport& report) {
            return outcomeOf(scans_.source(), report);
        });
}

// uses-cert: stamp GOLD A3C0-1B0F-3959-ECB0
std::expected<api::BandScanView, api::PortFailure> RadioScanAdapter::scanBand(
    api::TunerBand band, core::Delay<core::ms> within)
{
    const radio::ScanRequest request{.kind = radio::ScanKind::Full,
                                     .band = radioBandOf(band),
                                     .budget = within - kFullScanMargin};
    return scans_.runKeepingPartial(request, within)
        .and_then(finished)
        .transform([&](const radio::ScanReport& report) {
            return listsOf(scans_.source(), report);
        });
}

// uses-cert: stamp GOLD C9C6-F9B1-E3E6-E1DC
std::expected<api::SpectrumView, api::PortFailure> RadioScanAdapter::snapshot()
    const
{
    if (!analog_.analogOn()) {
        return std::unexpected(api::PortFailure::AnalogOff);
    }
    return spectrumViewOf(scans_.source());
}

// uses-cert: stamp GOLD 8982-5365-EF33-E3E8
std::expected<void, api::PortFailure> RadioScanAdapter::start(
    api::TunerBand band)
{
    return scans_.launch({.kind = radio::ScanKind::Spectrum,
                          .band = radioBandOf(band),
                          .budget = kSpectrumLimits.budget},
                         kSpectrumLimits.route);
}

}  // namespace radio_api
