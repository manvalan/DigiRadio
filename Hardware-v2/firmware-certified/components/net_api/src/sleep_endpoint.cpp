// uses-cert: stamp-file GOLD 3039-2D7F-FF98-0BA8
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
// uses-cert: stamp GOLD EFE2-DA79-E497-6AB0
boot::HttpResponse refusedBody(std::string_view token)
{
    return {boot::HttpStatus::BadRequest, legacyErrorAnswer(token)};
}

/// Length that will be chosen once the request is taken.
// uses-cert: stamp GOLD 79A0-4092-105F-9581
core::Delay<svc::minute> chosenBy(const svc::SleepRequest& wanted)
{
    const auto* const start = std::get_if<svc::SleepStart>(&wanted);
    if (start == nullptr) {
        return core::Delay<svc::minute>{0};
    }
    return start->minutes.value();
}

}  // namespace

// uses-cert: stamp GOLD C0FD-B6E6-8442-465F
boot::HttpResponse SleepTimerEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (request.method == boot::HttpMethod::Get) {
        return read(request);
    }
    return write(request);
}

// uses-cert: stamp GOLD 4CEE-BBCD-6AA2-B005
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

// uses-cert: stamp GOLD DBEB-502C-F4DE-89EF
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

// uses-cert: stamp GOLD A0AE-49C0-E56E-5A16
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
