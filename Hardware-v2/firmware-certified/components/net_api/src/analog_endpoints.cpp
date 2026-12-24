// uses-cert: stamp-file GOLD 1AF1-093A-14B6-67D6
/// @file
/// The analog routes: gate, one command through the dispatcher, answer.

#include "api/analog_endpoints.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <string_view>

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/platform_answers.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

using commands::CommandId;

/// 200 with the state or preference reached.
// uses-cert: stamp GOLD 4BB0-0A5E-0289-0483
boot::HttpResponse switchResponse(std::string_view token)
{
    return okResponse(statusAnswer(token));
}

/// The command of a power route.
// uses-cert: stamp GOLD DAA3-1A71-01D2-C95F
CommandId powerCommand(AnalogSwitch wanted)
{
    return wanted == AnalogSwitch::On ? CommandId::AnalogOn
                                      : CommandId::AnalogOff;
}

/// The command of a preference route.
// uses-cert: stamp GOLD 559F-D347-B1C7-5441
CommandId autoCommand(AnalogSwitch wanted)
{
    return wanted == AnalogSwitch::On ? CommandId::AnalogAutoOn
                                      : CommandId::AnalogAutoOff;
}

}  // namespace

// uses-cert: stamp GOLD 8352-E7A4-3B4A-C53C
boot::HttpResponse AnalogPowerEndpoint::handle(
    const boot::HttpRequest& request)
{
    const Route route{boot::HttpMethod::Post, powerCommand(wanted_)};
    if (const auto refusal = refusalOf(request, route, ports_.gate)) {
        return *refusal;
    }
    const auto done = ports_.dispatcher.handleAnalog(
        route.command, commands::Channel::Http, ports_.control,
        ports_.clock.now());
    if (!done) {
        return platformFailureResponse(done.error());
    }
    return switchResponse(wanted_ == AnalogSwitch::On ? tokens::kOn
                                                      : tokens::kOff);
}

// uses-cert: stamp GOLD 84F1-9882-3029-FB7C
boot::HttpResponse AnalogAutoEndpoint::handle(
    const boot::HttpRequest& request)
{
    const Route route{boot::HttpMethod::Post, autoCommand(wanted_)};
    if (const auto refusal = refusalOf(request, route, ports_.gate)) {
        return *refusal;
    }
    const auto done = ports_.dispatcher.handleAnalogAuto(
        route.command, commands::Channel::Http, ports_.preference);
    if (!done) {
        return platformFailureResponse(done.error());
    }
    const bool stored =
        ports_.preference.current() == power::AutoPreference::On;
    return switchResponse(stored ? tokens::kOn : tokens::kOff);
}

// uses-cert: stamp GOLD FFCA-AFF7-7AE9-5452
boot::HttpResponse ListenStopEndpoint::handle(
    const boot::HttpRequest& request)
{
    const Route route{boot::HttpMethod::Post, CommandId::AnalogOff};
    if (const auto refusal = refusalOf(request, route, ports_.gate)) {
        return *refusal;
    }
    const auto stopped =
        ports_.stop.stop(commands::Channel::Http, ports_.clock.now());
    if (!stopped) {
        return platformFailureResponse(stopped.error());
    }
    if (*stopped == ListenStopped::Stopping) {
        return boot::HttpResponse{boot::HttpStatus::Accepted,
                                  statusAnswer(tokens::kStopping)};
    }
    return switchResponse(tokens::kOff);
}

}  // namespace api
