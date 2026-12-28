// uses-cert: stamp-file GOLD 24FE-CDDC-73BA-B3D0
/// @file
/// The curve of the scan data as the HTTP port answers it.

#include "radio_api/curve_view_map.hpp"

#include <algorithm>
#include <array>
#include <iterator>
#include <optional>
#include <string>
#include <utility>

#include "radio/curve_constants.hpp"
#include "radio/curve_math.hpp"
#include "radio_api/scan_limit_constants.hpp"

namespace radio_api {

namespace {

static_assert(std::to_underlying(api::CurveError::Radio) ==
                  std::to_underlying(radio::CurveError::Radio),
              "the errors of the port follow those of the curve");

/// The error of the port for an error of the curve.
// uses-cert: stamp GOLD A1E9-5420-A1A1-081C
api::CurveError errorOf(radio::CurveError error) noexcept
{
    return static_cast<api::CurveError>(std::to_underlying(error));
}

/// The state of the port: a failure without a fault was a cancel.
// uses-cert: stamp GOLD EA17-4B25-77FC-569B
api::CurveJobState stateOf(const radio::ScanReport& report) noexcept
{
    if (report.kind != radio::ScanKind::AntennaCurve) {
        return api::CurveJobState::Idle;
    }
    switch (report.state) {
        case radio::ScanState::Running:
            return api::CurveJobState::Running;
        case radio::ScanState::Done:
            return api::CurveJobState::Done;
        case radio::ScanState::Failed:
            return report.tally.fault ? api::CurveJobState::Failed
                                      : api::CurveJobState::Cancelled;
        default:
            return api::CurveJobState::Idle;
    }
}

/// Why a curve that stopped gives no proposal.
// uses-cert: stamp GOLD FC84-1FB3-5DCE-350E
std::optional<api::CurveError> stopOf(api::CurveJobState state) noexcept
{
    if (state == api::CurveJobState::Failed) {
        return api::CurveError::Radio;
    }
    if (state == api::CurveJobState::Cancelled) {
        return api::CurveError::Cancelled;
    }
    return std::nullopt;
}

/// The capacitor as the port gives it.
// uses-cert: stamp GOLD 1678-8159-F967-94D4
std::uint8_t capOf(radio::AntennaCapacitor capacitor) noexcept
{
    return static_cast<std::uint8_t>(capacitor.chipValue());
}

/// One point of the port.
// uses-cert: stamp GOLD 6E7D-2975-2EEF-3EB1
api::CurvePointView pointViewOf(const radio::CurvePoint& point)
{
    return {std::string(point.channel.name()), capOf(point.capacitor),
            static_cast<double>(point.rssi.q8) / radio::kFineRssiPerDb};
}

/// The kind of a proposal as the port gives it.
// uses-cert: stamp GOLD 968C-EE7F-CD37-B793
api::CurveKindView kindOf(radio::CurveKind kind) noexcept
{
    return kind == radio::CurveKind::Offset ? api::CurveKindView::Offset
                                            : api::CurveKindView::Line;
}

/// The proposal of the port.
// uses-cert: stamp GOLD FD45-7882-77C4-1CEC
api::CurveProposalView proposalViewOf(const radio::CurveFit& fit)
{
    api::CurveProposalView proposal{{fit.codes.slope, fit.codes.intercept},
                                    {},
                                    kindOf(fit.kind)};
    for (std::size_t place = 0; place < fit.best.size(); ++place) {
        const radio::ChannelBest& best = fit.best.at(place);
        proposal.best.push_back(
            {std::string(best.channel.name()), capOf(best.capacitor)});
    }
    return proposal;
}

}  // namespace

// uses-cert: stamp GOLD BA13-DA2E-2904-CE9B
std::expected<radio::DabChannelSet, api::JobFailure> channelSetOf(
    const api::CurveChannels& asked)
{
    std::vector<std::string_view> names(asked.names.begin(),
                                        asked.names.end());
    if (names.empty()) {
        names.assign(radio::kCurveDefaultChannels.begin(),
                     radio::kCurveDefaultChannels.end());
    }
    radio::DabChannelSet set;
    for (const std::string_view name : names) {
        const auto channel = radio::dabChannelNamed(name);
        if (!channel) {
            return std::unexpected(api::JobFailure::UnknownChannel);
        }
        set.add(*channel);
    }
    return set;
}

// uses-cert: stamp GOLD 33C6-17C2-A848-8258
std::vector<radio::CurvePoint> curvePointsOf(const radio::IScanSource& source)
{
    std::array<std::optional<radio::SpectrumPoint>, kScanCopyChunk> chunk{};
    std::vector<radio::CurvePoint> points;
    std::size_t from = 0;
    for (std::size_t got = source.copyPoints(from, chunk); got != 0;
         got = source.copyPoints(from, chunk)) {
        from += got;
        for (std::size_t each = 0; each < got; ++each) {
            const radio::SpectrumPoint& point = *chunk.at(each);
            if (point.curve && point.channel) {
                points.push_back({*point.channel, point.curve->capacitor,
                                  point.curve->rssi});
            }
        }
    }
    return points;
}

// uses-cert: stamp GOLD D1A2-C86F-F8E9-0D67
std::expected<radio::CurveFit, api::CurveError> fitOf(
    const radio::ScanReport& report,
    std::span<const radio::CurvePoint> points)
{
    if (stateOf(report) != api::CurveJobState::Done ||
        report.completeness != radio::ScanCompleteness::Complete) {
        return std::unexpected(api::CurveError::Incomplete);
    }
    // A dropped channel gives no best, whatever points it left.
    std::vector<radio::CurvePoint> kept;
    std::ranges::copy_if(points, std::back_inserter(kept),
                         [&](const radio::CurvePoint& point) {
                             return !report.tally.dropped.contains(
                                 point.channel);
                         });
    return radio::proposeLine(kept).transform_error(errorOf);
}

// uses-cert: stamp GOLD 389C-37E9-F244-967B
api::CurveJobView curveViewOf(const radio::ScanReport& report,
                              std::span<const radio::CurvePoint> points,
                              const radio::ResolvedVaractor& inUse)
{
    api::CurveJobView view{.state = stateOf(report),
                           .inUse = inUseViewOf(inUse)};
    if (view.state == api::CurveJobState::Idle) {
        return view;
    }
    view.progress = report.progress;
    for (const radio::CurvePoint& point : points) {
        view.points.push_back(pointViewOf(point));
    }
    view.error = stopOf(view.state);
    if (view.state == api::CurveJobState::Done) {
        const auto fit = fitOf(report, points);
        if (fit) {
            view.proposal = proposalViewOf(*fit);
        } else {
            view.error = fit.error();
        }
    }
    return view;
}

// uses-cert: stamp GOLD 1925-E0F0-9CBF-59B7
api::VaractorInUseView inUseViewOf(
    const radio::ResolvedVaractor& resolved) noexcept
{
    const radio::VaractorCodes codes = resolved.line.codes();
    return {{codes.slope, codes.intercept},
            resolved.origin == radio::VaractorOrigin::Nvs
                ? api::VaractorOriginView::Nvs
                : api::VaractorOriginView::Factory};
}

// uses-cert: stamp GOLD 77A9-21D9-6475-1881
api::JobFailure jobFailureOf(api::PortFailure failure) noexcept
{
    switch (failure) {
        case api::PortFailure::AnalogOff:
            return api::JobFailure::AnalogOff;
        case api::PortFailure::Busy:
            return api::JobFailure::Busy;
        case api::PortFailure::Timeout:
            return api::JobFailure::Timeout;
        case api::PortFailure::Unavailable:
            return api::JobFailure::Unavailable;
        default:
            return api::JobFailure::Rejected;
    }
}

}  // namespace radio_api
