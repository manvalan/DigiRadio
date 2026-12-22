// uses-cert: stamp-file GOLD A7AE-BA70-9264-F7B9
/// @file
/// What the tuner is asked to do to recall a saved station.
#pragma once

#include <optional>

#include "api/tuner_views.hpp"
#include "svc/station.hpp"

namespace api {

/// The calls of the tuner that bring a saved station back.
// uses-cert: stamp GOLD 9759-9E82-87AC-3AB6
struct StationRecall {
    /// The tune, always made.
    TuneRequest tune;
    /// The DAB programme to start after it, when the station names one.
    std::optional<PlayRequest> play;
};

/// The recall of a target. A DAB target plays only when both its service
/// and its component are known.
[[nodiscard]] StationRecall recallOf(const svc::TuneTarget &target);

}  // namespace api
