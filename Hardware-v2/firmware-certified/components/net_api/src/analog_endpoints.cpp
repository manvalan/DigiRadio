// uses-cert: stamp-file GOLD D2CC-22DB-4413-DBF5
/// @file
/// The analog routes: gate, one command through the dispatcher, answer.

#include "api/analog_endpoints.hpp"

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

/// The uptime in the 32 bits the analog control counts in; it wraps as the
/// control expects.
// uses-cert: stamp GOLD 8846-78D9-5AE0-5AD3
std::uint32_t uptimeMsOf(const core::IMonotonicClock& clock)
{
    return static_cast<std::uint32_t>(clock.now().fromOrigin().value());
}

}  // namespace

// uses-cert: stamp GOLD 1CD8-D0A5-AE0F-93B8
boot::HttpResponse AnalogPowerEndpoint::handle(
    const boot::HttpRequest& request)
{
    const Route route{boot::HttpMethod::Post, powerCommand(wanted_)};
    if (const auto refusal = refusalOf(request, route, ports_.gate)) {
        return *refusal;
    }
    const auto done = ports_.dispatcher.handleAnalog(
        route.command, commands::Channel::Http, ports_.control,
        uptimeMsOf(ports_.clock));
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

}  // namespace api
