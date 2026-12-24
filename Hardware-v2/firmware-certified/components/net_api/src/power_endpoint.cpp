// uses-cert: stamp-file GOLD 13C8-F061-8D2D-CE46
/// @file
/// The standby route: gate, body, one port call, answer.

#include "api/power_endpoint.hpp"

#include "api/dsp_answers.hpp"
#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/system_codec.hpp"

namespace api {

namespace {

using commands::CommandId;

/// The answer of a change that failed.
// uses-cert: stamp GOLD F416-DE07-07CB-4908
boot::HttpResponse changeFailure(PortFailure failure)
{
    if (failure == PortFailure::Rejected) {
        return dspFailureResponse(failure);
    }
    return portFailureResponse(PortDomain::System, failure);
}

}  // namespace

// uses-cert: stamp GOLD 91B1-E04E-1C32-9A73
boot::HttpResponse PowerEndpoint::handle(const boot::HttpRequest& request)
{
    if (request.method == boot::HttpMethod::Get) {
        return read(request);
    }
    return write(request);
}

// uses-cert: stamp GOLD F7F7-D439-18CC-541F
boot::HttpResponse PowerEndpoint::read(const boot::HttpRequest& request) const
{
    const Route route{boot::HttpMethod::Get, CommandId::SystemRead};
    if (const auto refusal = refusalOf(request, route, gate_)) {
        return *refusal;
    }
    const auto state = port_.state();
    if (!state) {
        return portFailureResponse(PortDomain::System, state.error());
    }
    return okResponse(serializePowerState(*state));
}

// uses-cert: stamp GOLD AF8D-0D47-5880-FD99
boot::HttpResponse PowerEndpoint::write(const boot::HttpRequest& request)
{
    const Route route{boot::HttpMethod::Post, CommandId::PowerControl};
    if (const auto refusal = refusalOf(request, route, gate_)) {
        return *refusal;
    }
    const auto wanted = parsePowerState(request.body);
    if (!wanted) {
        return requestErrorResponse(BodyRule::ByMember, wanted.error());
    }
    const auto done = port_.set(*wanted);
    if (!done) {
        return changeFailure(done.error());
    }
    return okResponse(serializePowerState(*wanted));
}

}  // namespace api
