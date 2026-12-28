// uses-cert: stamp-file GOLD AA05-C793-6B46-6EF2
/// @file
/// The published curve of the antenna as the HTTP port answers it.
#pragma once

#include <expected>
#include <span>
#include <vector>

#include "api/curve_views.hpp"
#include "api/job_failure.hpp"
#include "api/port_failure.hpp"
#include "radio/curve_types.hpp"
#include "radio/dab_channel_set.hpp"
#include "radio/scan_ports.hpp"
#include "radio/varactor_line.hpp"

namespace radio_api {

/// The channels of the names, the default ones when there are none.
/// UnknownChannel for a name the Band III plan does not have.
[[nodiscard]] std::expected<radio::DabChannelSet, api::JobFailure>
channelSetOf(const api::CurveChannels& asked);

/// The points of the curve published, in the order measured.
[[nodiscard]] std::vector<radio::CurvePoint> curvePointsOf(
    const radio::IScanSource& source);

/// The line of a curve that ended complete; Incomplete for any other
/// report, else why the points give no line.
[[nodiscard]] std::expected<radio::CurveFit, api::CurveError> fitOf(
    const radio::ScanReport& report,
    std::span<const radio::CurvePoint> points);

/// The view of the last report: Idle when it is not a curve.
[[nodiscard]] api::CurveJobView curveViewOf(
    const radio::ScanReport& report,
    std::span<const radio::CurvePoint> points,
    const radio::ResolvedVaractor& inUse);

/// The line in use and its origin.
[[nodiscard]] api::VaractorInUseView inUseViewOf(
    const radio::ResolvedVaractor& resolved) noexcept;

/// The failure of a job route for a failed call of the radio task.
[[nodiscard]] api::JobFailure jobFailureOf(api::PortFailure failure) noexcept;

}  // namespace radio_api
