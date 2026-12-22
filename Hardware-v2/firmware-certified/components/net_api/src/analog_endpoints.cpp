// uses-cert: stamp-file GOLD A681-BC1A-5C80-C123
/// @file
/// The analog routes: gate, one command through the dispatcher, answer.

#include "api/analog_endpoints.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <string_view>

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

using boot::HttpStatus;
using commands::CommandId;
using platform::PlatformError;

/// Status and reason of one failed command.
// uses-cert: stamp GOLD 0FF0-9C4D-DCEF-1F60
struct AnalogFailureRow {
    PlatformError error;
    HttpStatus status;
    std::string_view reason;
};

/// The errors with their own answer.
constexpr auto kAnalogFailureRows = std::to_array<AnalogFailureRow>({
    {PlatformError::Denied, HttpStatus::Forbidden, tokens::kForbidden},
    {PlatformError::OtaInProgress, HttpStatus::Conflict,
     tokens::kOtaInProgress},
    {PlatformError::NotPowered, HttpStatus::Conflict,
     tokens::kChargeNotSafe},
});

/// The answer of every other error.
constexpr AnalogFailureRow kOtherFailure{
    PlatformError::Driver, HttpStatus::InternalError, tokens::kPinError};

/// The answer of a failed command.
// uses-cert: stamp GOLD A2B8-D6A8-3DCD-3933
boot::HttpResponse failureResponse(PlatformError error)
{
    const auto found = std::ranges::find(kAnalogFailureRows, error,
                                         &AnalogFailureRow::error);
    const AnalogFailureRow& row =
        found == kAnalogFailureRows.end() ? kOtherFailure : *found;
    return boot::HttpResponse{row.status, errorAnswer(row.reason)};
}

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

// uses-cert: stamp GOLD B1A6-871D-1AB9-E40E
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
        return failureResponse(done.error());
    }
    return switchResponse(wanted_ == AnalogSwitch::On ? tokens::kOn
                                                      : tokens::kOff);
}

// uses-cert: stamp GOLD 6E37-3F18-B221-B07A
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
        return failureResponse(done.error());
    }
    const bool stored =
        ports_.preference.current() == power::AutoPreference::On;
    return switchResponse(stored ? tokens::kOn : tokens::kOff);
}

}  // namespace api
