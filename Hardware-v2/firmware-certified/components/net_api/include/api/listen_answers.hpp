// uses-cert: stamp-file GOLD 0D03-E9D5-3BE2-F35C
/// @file
/// What a listening command answers before it reaches the tuner.
#pragma once

#include <optional>

#include "api/command_gate.hpp"
#include "boot/endpoint.hpp"
#include "core/monotonic_clock.hpp"
#include "api/listen_start.hpp"
#include "svc/station.hpp"

namespace api {

/// What the listening routes use; everything outlives the endpoints.
// uses-cert: stamp GOLD BD9E-64C3-7AC4-2E62
struct ListenPorts {
    /// Powers the analog side on for a listening command.
    IListenStart& start;
    /// Time of the command.
    const core::IMonotonicClock& clock;
    /// Admits AnalogOn, as POST /api/analog/on asks.
    const ICommandGate& gate;
};

/// Asks the port to start listening over HTTP, when the gate admits
/// AnalogOn as POST /api/analog/on asks; otherwise the command goes on as
/// before. Nothing while the analog side is on: the command goes on, and
/// calls listenedOver() once it succeeds. 202 {"status":"starting"} while
/// it comes on: the radio then resumes the target, or the last station
/// without one. A refusal answers as POST /api/analog/on does (see
/// api/platform_answers.hpp), except Denied: 503 analog_off, as before.
[[nodiscard]] std::optional<boot::HttpResponse> listenStop(
    const ListenPorts& ports, const std::optional<svc::TuneTarget>& target);

/// Tells the port that a command ran over HTTP with the analog side on,
/// when the gate admits AnalogOn.
void listenedOver(const ListenPorts& ports);

}  // namespace api
