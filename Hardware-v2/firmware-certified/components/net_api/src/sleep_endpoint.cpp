// uses-cert: stamp-file GOLD C1F1-2669-96E9-D16B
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

/// Time that will be left once the request is taken.
// uses-cert: stamp GOLD 743F-996C-84E8-FA16
core::Delay<core::s> leftAfter(const svc::SleepRequest& wanted)
{
    const auto* const start = std::get_if<svc::SleepStart>(&wanted);
    if (start == nullptr) {
        return core::Delay<core::s>{0};
    }
    return core::convertTo<core::s>(start->minutes.value());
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

// uses-cert: stamp GOLD AAB1-1F10-767E-5E09
boot::HttpResponse SleepTimerEndpoint::read(
    const boot::HttpRequest& request) const
{
    const Route route{boot::HttpMethod::Get, CommandId::TimerRead};
    if (const auto refusal = refusalOf(request, route, gate_)) {
        return *refusal;
    }
    return okResponse(serializeSleepState(port_.status().remaining));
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

// uses-cert: stamp GOLD 764E-A013-9580-D4BA
boot::HttpResponse SleepTimerEndpoint::ask(const svc::SleepRequest& wanted)
{
    // The mailbox refuses only a start with the analog supply off.
    if (!port_.request(wanted)) {
        return portFailureResponse(PortDomain::System,
                                   PortFailure::AnalogOff);
    }
    return okResponse(serializeSleepState(leftAfter(wanted)));
}

}  // namespace api
