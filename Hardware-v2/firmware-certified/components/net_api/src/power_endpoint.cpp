// uses-cert: stamp-file GOLD C6C1-C4E4-8936-5CB5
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
// uses-cert: stamp GOLD 4066-C500-C616-CC10
boot::HttpResponse changeFailure(PortFailure failure)
{
    if (failure == PortFailure::Rejected) {
        return dspFailureResponse(failure);
    }
    return portFailureResponse(PortDomain::System, failure);
}

}  // namespace

// uses-cert: stamp GOLD 3F07-BCA0-77EB-E8E7
boot::HttpResponse PowerEndpoint::handle(const boot::HttpRequest& request)
{
    if (request.method == boot::HttpMethod::Get) {
        return read(request);
    }
    return write(request);
}

// uses-cert: stamp GOLD F05E-B156-DC42-A202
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

// uses-cert: stamp GOLD 6A43-DF5C-0493-7509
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
