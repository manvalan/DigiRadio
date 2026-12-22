// uses-cert: stamp-file GOLD 67FC-8FBF-EEDF-FC5A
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
// uses-cert: stamp GOLD 13CE-F979-CCCC-84A2
radio::Band radioBandOf(api::TunerBand band) noexcept
{
    return band == api::TunerBand::Dab ? radio::Band::Dab : radio::Band::Fm;
}

/// Route and budget of a find: the FM one also fits the patience of the app.
// uses-cert: stamp GOLD B3E3-8D03-1456-0C0E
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
// uses-cert: stamp GOLD F3F8-5113-07A0-CD61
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
// uses-cert: stamp GOLD 5428-B8D4-EE2B-3BA1
std::expected<radio::ScanReport, api::PortFailure> finished(
    const radio::ScanReport& report)
{
    if (report.state != radio::ScanState::Done) {
        return std::unexpected(api::PortFailure::TuneFailed);
    }
    return report;
}

/// The stations of a band scan that ended.
// uses-cert: stamp GOLD 4900-F5F1-7CE7-1671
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

// uses-cert: stamp GOLD EF51-AF56-B18C-817C
RadioScanAdapter::RadioScanAdapter(
    ScanCall& scans, const radio::IAnalogState& analog) noexcept
    : scans_(scans), analog_(analog)
{
}

std::expected<api::ScanOutcome, api::PortFailure>
// uses-cert: stamp GOLD 7CCB-874B-3087-E9EA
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

// uses-cert: stamp GOLD 5424-1E51-491A-6001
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

// uses-cert: stamp GOLD 31A0-CA8E-9039-EB3A
std::expected<api::SpectrumView, api::PortFailure> RadioScanAdapter::snapshot()
    const
{
    if (!analog_.analogOn()) {
        return std::unexpected(api::PortFailure::AnalogOff);
    }
    return spectrumViewOf(scans_.source());
}

// uses-cert: stamp GOLD 89D9-6FC6-D4FA-4611
std::expected<void, api::PortFailure> RadioScanAdapter::start(
    api::TunerBand band)
{
    return scans_.launch({.kind = radio::ScanKind::Spectrum,
                          .band = radioBandOf(band),
                          .budget = kSpectrumLimits.budget},
                         kSpectrumLimits.route);
}

}  // namespace radio_api
