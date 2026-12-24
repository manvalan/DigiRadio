// uses-cert: stamp-file GOLD FA5D-5652-FABF-FDBB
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
// uses-cert: stamp GOLD 734D-3DFA-B88E-DA9C
boot::HttpResponse switchResponse(std::string_view token)
{
    return okResponse(statusAnswer(token));
}

/// The command of a power route.
// uses-cert: stamp GOLD 387C-3752-B542-642D
CommandId powerCommand(AnalogSwitch wanted)
{
    return wanted == AnalogSwitch::On ? CommandId::AnalogOn
                                      : CommandId::AnalogOff;
}

/// The command of a preference route.
// uses-cert: stamp GOLD CFB5-DD89-7E11-65A9
CommandId autoCommand(AnalogSwitch wanted)
{
    return wanted == AnalogSwitch::On ? CommandId::AnalogAutoOn
                                      : CommandId::AnalogAutoOff;
}

}  // namespace

// uses-cert: stamp GOLD 5E5C-CF8E-7DCB-3B15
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

// uses-cert: stamp GOLD 5573-FA9F-F7C5-95FE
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

// uses-cert: stamp GOLD 9FE6-4C1E-12BB-9275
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
