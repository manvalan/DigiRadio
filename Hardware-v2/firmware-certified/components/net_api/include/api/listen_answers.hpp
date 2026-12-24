// uses-cert: stamp-file GOLD 113D-E42C-5856-25DC
/// @file
/// What a listening command answers before it reaches the tuner.
#pragma once

#include <optional>

#include "boot/endpoint.hpp"
#include "core/monotonic_clock.hpp"
#include "api/listen_start.hpp"
#include "svc/station.hpp"

namespace api {

/// What the listening routes use; everything outlives the endpoints.
// uses-cert: stamp GOLD 0234-3395-C47C-C84E
struct ListenPorts {
    /// Powers the analog side on for a listening command.
    IListenStart& start;
    /// Time of the command.
    const core::IMonotonicClock& clock;
};

/// Asks the port to start listening over HTTP. Nothing while the analog
/// side is on: the command goes on, and calls listenedOver() once it
/// succeeds.
/// 202 {"status":"starting"} while it comes on: the radio then resumes the
/// target, or the last station without one. A refusal answers as
/// POST /api/analog/on does (see api/platform_answers.hpp).
[[nodiscard]] std::optional<boot::HttpResponse> listenStop(
    const ListenPorts& ports, const std::optional<svc::TuneTarget>& target);

/// Tells the port that a command ran over HTTP with the analog side on.
void listenedOver(const ListenPorts& ports);

}  // namespace api
