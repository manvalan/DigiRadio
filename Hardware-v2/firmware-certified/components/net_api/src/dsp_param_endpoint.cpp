// uses-cert: stamp-file GOLD F9C0-15B3-456B-AC32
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
// uses-cert: stamp GOLD 7577-08D6-6364-9EAC
boot::HttpResponse writeFailure(PortFailure failure)
{
    if (failure == PortFailure::NotFound) {
        return {boot::HttpStatus::NotFound,
                errorAnswer(tokens::kUnknownParam)};
    }
    return dspFailureResponse(failure);
}

}  // namespace

// uses-cert: stamp GOLD 3F46-B253-6B1E-7B02
boot::HttpResponse DspParamEndpoint::handle(const boot::HttpRequest& request)
{
    if (request.method == boot::HttpMethod::Put) {
        return write(request);
    }
    return read(request);
}

// uses-cert: stamp GOLD B577-F596-FE44-AEAE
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

// uses-cert: stamp GOLD 52A4-6201-B38A-3A48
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
