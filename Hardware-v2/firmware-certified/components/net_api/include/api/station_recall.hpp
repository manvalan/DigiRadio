// uses-cert: stamp-file GOLD 7020-CA6A-D3C9-420B
/// @file
/// What the tuner is asked to do to recall a saved station.
#pragma once

#include <optional>

#include "api/tuner_views.hpp"
#include "svc/station.hpp"

namespace api {

/// The calls of the tuner that bring a saved station back.
// uses-cert: stamp GOLD EC65-E894-5304-0504
struct StationRecall {
    /// The tune, always made.
    TuneRequest tune;
    /// The DAB programme to start after it, when the station names one.
    std::optional<PlayRequest> play;
};

/// The recall of a target. A DAB target plays only when both its service
/// and its component are known.
[[nodiscard]] StationRecall recallOf(const svc::TuneTarget &target);

/// The target a tune request reaches, so that the radio can resume it: an
/// FM frequency, or a DAB ensemble without its service. None when the
/// request names no target a station could hold.
[[nodiscard]] std::optional<svc::TuneTarget> targetOf(
    const TuneRequest &tune);

}  // namespace api
