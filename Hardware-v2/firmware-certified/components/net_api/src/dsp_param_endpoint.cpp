// uses-cert: stamp-file GOLD E514-9182-9FFF-192A
/// @file
/// The parameter routes: gate, body, one call of the port, answer.
#include "api/dsp_param_endpoint.hpp"

#include "api/dsp_answers.hpp"
#include "api/dsp_param_codec.hpp"
#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/status_answers.hpp"

namespace api {
namespace {

/// What the list serves.
constexpr Route kListRoute{boot::HttpMethod::Get,
                           commands::CommandId::DspRead};

/// What the write serves.
constexpr Route kWriteRoute{boot::HttpMethod::Put,
                            commands::CommandId::DspWrite};

/// The answer to a write that failed.
// uses-cert: stamp GOLD F686-5A1C-B5D9-A2A7
boot::HttpResponse writeFailure(PortFailure failure)
{
    if (failure == PortFailure::NotFound) {
        return {boot::HttpStatus::NotFound,
                errorAnswer(tokens::kUnknownParam)};
    }
    return dspFailureResponse(failure);
}

}  // namespace

// uses-cert: stamp GOLD 25A9-004C-22BC-854D
boot::HttpResponse DspParamEndpoint::handle(const boot::HttpRequest& request)
{
    if (request.method == boot::HttpMethod::Put) {
        return write(request);
    }
    return read(request);
}

// uses-cert: stamp GOLD 2C99-FB48-D07C-2FAC
boot::HttpResponse DspParamEndpoint::read(
    const boot::HttpRequest& request) const
{
    if (const auto refusal = refusalOf(request, kListRoute, gate_)) {
        return *refusal;
    }
    const auto params = port_.list();
    if (!params) {
        return dspFailureResponse(params.error());
    }
    return okResponse(serializeDspParams(*params));
}

// uses-cert: stamp GOLD FF8F-EEE3-C8D4-04B5
boot::HttpResponse DspParamEndpoint::write(const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kWriteRoute, gate_)) {
        return *refusal;
    }
    const auto wanted = parseDspParamWrite(request.body);
    if (!wanted) {
        return requestErrorResponse(BodyRule::ByMember, wanted.error());
    }
    const auto done = port_.write(wanted->name, wanted->value);
    if (!done) {
        return writeFailure(done.error());
    }
    return okResponse(statusAnswer(tokens::kSaved));
}

}  // namespace api
