// uses-cert: stamp-file GOLD 750A-6A02-B047-8483
/// @file
/// The scan ports over the queue of the radio task.

#include "radio_api/radio_scan_adapter.hpp"

#include "radio_api/scan_limit_constants.hpp"
#include "radio_api/scan_view_map.hpp"

namespace radio_api {

namespace {

/// The radio band of a port band.
// uses-cert: stamp GOLD 13CE-F979-CCCC-84A2
radio::Band radioBandOf(api::TunerBand band) noexcept
{
    return band == api::TunerBand::Dab ? radio::Band::Dab : radio::Band::Fm;
}

/// The legacy count of a search that names none.
// uses-cert: stamp GOLD 046F-FCFE-007B-7988
radio::ScanStepLimit limitOf(const api::StationSearch& search) noexcept
{
    const std::uint8_t usual = search.band == api::TunerBand::Dab
                                   ? radio::kScanDefaultDabSteps
                                   : radio::kScanDefaultFmSteps;
    const std::uint8_t asked =
        search.maxSteps ? search.maxSteps->value() : usual;
    return *radio::ScanStepLimit::make(asked);
}

/// The request of a search; Rejected when the name cannot be one.
// uses-cert: stamp GOLD F4E8-1227-46A3-DA7C
std::expected<radio::ScanRequest, api::PortFailure> findOf(
    const api::StationSearch& search, core::Delay<core::ms> budget)
{
    const auto name = radio::StationText::make(search.name);
    if (!name) {
        return std::unexpected(api::PortFailure::Rejected);
    }
    return radio::ScanRequest{.kind = radio::ScanKind::Find,
                              .band = radioBandOf(search.band),
                              .name = *name,
                              .limit = limitOf(search),
                              .budget = budget};
}

/// The report of a scan that ended well; TuneFailed otherwise.
// uses-cert: stamp GOLD 5428-B8D4-EE2B-3BA1
std::expected<radio::ScanReport, api::PortFailure> finished(
    const radio::ScanReport& report)
{
    if (report.state != radio::ScanState::Done) {
        return std::unexpected(api::PortFailure::TuneFailed);
    }
    return report;
}

/// The lists of the band scanned.
// uses-cert: stamp GOLD E02C-9902-4F94-ED15
api::BandListView listsOf(const radio::IScanSource& source,
                          const radio::ScanReport& report)
{
    const bool whole =
        report.completeness == radio::ScanCompleteness::Complete;
    return {.completeness = whole ? api::ListCompleteness::Complete
                                  : api::ListCompleteness::Incomplete,
            .fm = fmViewsOf(source),
            .dab = dabViewsOf(source)};
}

}  // namespace

// uses-cert: stamp GOLD 4D69-66F5-2222-C8DB
RadioScanAdapter::RadioScanAdapter(ScanCall& scans) noexcept : scans_(scans)
{
}

std::expected<api::SearchView, api::PortFailure>
// uses-cert: stamp GOLD 9481-CB0D-C507-DA62
RadioScanAdapter::scanStation(const api::StationSearch& search)
{
    const ScanLimits limits = search.band == api::TunerBand::Dab
                                  ? kFindDabLimits
                                  : kFindFmLimits;
    return findOf(search, limits.budget)
        .and_then([&](const radio::ScanRequest& request) {
            return scans_.run(request, limits.route);
        })
        .and_then(finished)
        .transform([&](const radio::ScanReport& report) {
            return searchViewOf(scans_.source(), report);
        });
}

// uses-cert: stamp GOLD AF53-8B2A-EBA5-F226
std::expected<api::BandListView, api::PortFailure> RadioScanAdapter::scanBand(
    api::TunerBand band)
{
    const ScanLimits limits =
        band == api::TunerBand::Dab ? kFullDabLimits : kFullFmLimits;
    const radio::ScanRequest request{.kind = radio::ScanKind::Full,
                                     .band = radioBandOf(band),
                                     .budget = limits.budget};
    return scans_.run(request, limits.route)
        .and_then(finished)
        .transform([&](const radio::ScanReport& report) {
            return listsOf(scans_.source(), report);
        });
}

// uses-cert: stamp GOLD C043-4513-8ABC-428D
std::expected<api::SpectrumView, api::PortFailure> RadioScanAdapter::snapshot()
    const
{
    return spectrumViewOf(scans_.source());
}

// uses-cert: stamp GOLD 76D4-91F7-5CCA-0481
std::expected<void, api::PortFailure> RadioScanAdapter::start(
    api::TunerBand band)
{
    return scans_.launch({.kind = radio::ScanKind::Spectrum,
                          .band = radioBandOf(band),
                          .budget = kSpectrumLimits.budget},
                         kSpectrumLimits.route);
}

}  // namespace radio_api
