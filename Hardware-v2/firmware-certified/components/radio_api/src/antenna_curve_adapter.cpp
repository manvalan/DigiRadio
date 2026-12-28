// uses-cert: stamp-file GOLD 0EBF-5BF5-7A41-BFD0
/// @file
/// The curve port over the queue of the radio task.

#include "radio_api/antenna_curve_adapter.hpp"

#include "api/curve_constants.hpp"
#include "radio/curve_constants.hpp"
#include "radio_api/curve_view_map.hpp"
#include "radio_api/scan_limit_constants.hpp"

namespace radio_api {

namespace {

static_assert(api::kMaxCurveChannels == radio::kCurveMaxChannels,
              "the HTTP layer and the radio take as many channels");

/// Whether the last report is a curve under way.
// uses-cert: stamp GOLD E196-2875-341A-D64C
bool curveRuns(const radio::ScanReport& report) noexcept
{
    return report.kind == radio::ScanKind::AntennaCurve &&
           report.state == radio::ScanState::Running;
}

}  // namespace

// uses-cert: stamp GOLD 00FB-828F-B2B1-C53A
AntennaCurveAdapter::AntennaCurveAdapter(
    const CurveAdapterPorts& ports) noexcept
    : scans_(ports.scans),
      analog_(ports.analog),
      store_(ports.store),
      resolver_(ports.store)
{
}

std::expected<api::CurveJobView, api::JobFailure>
// uses-cert: stamp GOLD 4A88-95C7-F07D-B44D
AntennaCurveAdapter::snapshot() const
{
    const radio::IScanSource& source = scans_.source();
    return curveViewOf(source.report(), curvePointsOf(source),
                       resolver_.resolve());
}

// uses-cert: stamp GOLD 5E28-1920-3BA6-EF3C
std::expected<void, api::JobFailure> AntennaCurveAdapter::start(
    const api::CurveChannels& channels)
{
    if (!analog_.analogOn()) {
        return std::unexpected(api::JobFailure::AnalogOff);
    }
    return channelSetOf(channels).and_then(
        [&](const radio::DabChannelSet& set) {
            return scans_
                .launch({.kind = radio::ScanKind::AntennaCurve,
                         .band = radio::Band::Dab,
                         .budget = kCurveLimits.budget,
                         .targets = {.channels = set}},
                        kCurveLimits.route)
                .transform_error(jobFailureOf);
        });
}

// uses-cert: stamp GOLD 5CCD-778E-2AAC-4893
std::expected<void, api::JobFailure> AntennaCurveAdapter::cancel()
{
    if (!curveRuns(scans_.source().report())) {
        return {};
    }
    return scans_.cancel(kCurveLimits.route).transform_error(jobFailureOf);
}

std::expected<api::VaractorInUseView, api::JobFailure>
// uses-cert: stamp GOLD 11D7-F2DC-48E6-1DD8
AntennaCurveAdapter::apply()
{
    const radio::IScanSource& source = scans_.source();
    const auto fit = fitOf(source.report(), curvePointsOf(source));
    if (!fit) {
        return std::unexpected(api::JobFailure::NotMeasured);
    }
    const auto line = radio::VaractorLine::make(fit->codes);
    if (!line) {
        return std::unexpected(api::JobFailure::NotMeasured);
    }
    if (!store_.save(*line)) {
        return std::unexpected(api::JobFailure::StoreFailed);
    }
    return inUse();
}

std::expected<api::VaractorInUseView, api::JobFailure>
// uses-cert: stamp GOLD F447-55D4-13E5-2648
AntennaCurveAdapter::factory()
{
    if (!store_.erase()) {
        return std::unexpected(api::JobFailure::StoreFailed);
    }
    return inUse();
}

// uses-cert: stamp GOLD 9F42-55E8-99DB-1C20
api::VaractorInUseView AntennaCurveAdapter::inUse() const noexcept
{
    return inUseViewOf(resolver_.resolve());
}

}  // namespace radio_api
