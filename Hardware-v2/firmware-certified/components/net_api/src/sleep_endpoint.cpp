// uses-cert: stamp-file GOLD B5CE-C570-8555-CCC7
/// @file
/// The sleep route: gate, body, one request to the mailbox, answer.

#include "api/sleep_endpoint.hpp"

#include <string_view>
#include <variant>

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/status_answers.hpp"
#include "api/timer_codec.hpp"

namespace api {

namespace {

using commands::CommandId;

/// 400 in the form of the legacy firmware.
// uses-cert: stamp GOLD 3B81-699E-738A-F159
boot::HttpResponse refusedBody(std::string_view token)
{
    return {boot::HttpStatus::BadRequest, legacyErrorAnswer(token)};
}

/// Length that will be chosen once the request is taken.
// uses-cert: stamp GOLD 03E6-E60E-A022-8A39
core::Delay<svc::minute> chosenBy(const svc::SleepRequest& wanted)
{
    const auto* const start = std::get_if<svc::SleepStart>(&wanted);
    if (start == nullptr) {
        return core::Delay<svc::minute>{0};
    }
    return start->minutes.value();
}

}  // namespace

// uses-cert: stamp GOLD 203A-391F-96AB-1241
boot::HttpResponse SleepTimerEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (request.method == boot::HttpMethod::Get) {
        return read(request);
    }
    return write(request);
}

// uses-cert: stamp GOLD B2BF-7283-D3AF-E1E9
boot::HttpResponse SleepTimerEndpoint::read(
    const boot::HttpRequest& request) const
{
    const Route route{boot::HttpMethod::Get, CommandId::TimerRead};
    if (const auto refusal = refusalOf(request, route, gate_)) {
        return *refusal;
    }
    const svc::SleepStatus status = port_.status();
    return okResponse(
        serializeSleepState(status.remaining, status.chosen));
}

// uses-cert: stamp GOLD E564-9F57-F00D-9978
boot::HttpResponse SleepTimerEndpoint::write(const boot::HttpRequest& request)
{
    const Route route{boot::HttpMethod::Post, CommandId::TimerWrite};
    if (const auto refusal = refusalOf(request, route, gate_)) {
        return *refusal;
    }
    if (request.body.empty()) {
        return refusedBody(tokens::kEmptyBody);
    }
    const auto wanted = parseSleepRequest(request.body);
    if (!wanted) {
        return refusedBody(tokens::kInvalidMinutes);
    }
    return ask(*wanted);
}

// uses-cert: stamp GOLD 2628-E366-269A-5857
boot::HttpResponse SleepTimerEndpoint::ask(const svc::SleepRequest& wanted)
{
    // The mailbox refuses only a start with the analog supply off.
    if (!port_.request(wanted)) {
        return portFailureResponse(PortDomain::System,
                                   PortFailure::AnalogOff);
    }
    const core::Delay<svc::minute> chosen = chosenBy(wanted);
    return okResponse(serializeSleepState(
        core::convertTo<core::s>(chosen), chosen));
}

}  // namespace api
