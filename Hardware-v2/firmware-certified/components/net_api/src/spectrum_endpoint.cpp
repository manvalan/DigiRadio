// uses-cert: stamp-file GOLD 612C-2911-442A-DF30
/// @file
/// The sweep route: gate, body, one call of the port, legacy answer.

#include "api/spectrum_endpoint.hpp"

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/spectrum_codec.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

/// What the read serves.
constexpr Route kReadRoute{boot::HttpMethod::Get,
                           commands::CommandId::RadioRead};
/// What the start serves: the sweep mutes and retunes.
constexpr Route kStartRoute{boot::HttpMethod::Post,
                            commands::CommandId::RadioControl};

/// An answer with the error body of the legacy firmware.
// uses-cert: stamp GOLD 3A81-EDFD-0E70-3838
boot::HttpResponse legacyError(boot::HttpStatus status,
                               std::string_view token)
{
    return {status, legacyErrorAnswer(token)};
}

/// The answer to a sweep the port did not start or read.
// uses-cert: stamp GOLD 6044-D631-702D-D9E9
boot::HttpResponse sweepFailure(PortFailure failure)
{
    if (failure == PortFailure::Rejected) {
        return legacyError(boot::HttpStatus::InternalError,
                           tokens::kNoResource);
    }
    return portFailureResponse(PortDomain::Spectrum, failure);
}

}  // namespace

// uses-cert: stamp GOLD AA3B-254A-C759-29A8
boot::HttpResponse SpectrumEndpoint::handle(const boot::HttpRequest& request)
{
    if (request.method == boot::HttpMethod::Post) {
        return start(request);
    }
    return read(request);
}

// uses-cert: stamp GOLD 4483-A511-6B08-FA2E
boot::HttpResponse SpectrumEndpoint::read(
    const boot::HttpRequest& request) const
{
    if (const auto refusal = refusalOf(request, kReadRoute, gate_)) {
        return *refusal;
    }
    const auto sweep = port_.snapshot();
    if (!sweep) {
        return sweepFailure(sweep.error());
    }
    return okResponse(serializeSpectrum(*sweep));
}

// uses-cert: stamp GOLD 6D78-D6F4-D2AB-233D
boot::HttpResponse SpectrumEndpoint::start(const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kStartRoute, gate_)) {
        return *refusal;
    }
    if (request.body.empty()) {
        return legacyError(boot::HttpStatus::BadRequest, tokens::kEmptyBody);
    }
    const auto band = parseSpectrumRequest(request.body);
    if (!band) {
        return legacyError(boot::HttpStatus::BadRequest,
                           tokens::kInvalidBand);
    }
    const auto started = port_.start(*band);
    if (!started) {
        return sweepFailure(started.error());
    }
    return {boot::HttpStatus::Accepted, statusAnswer(tokens::kStarted)};
}

}  // namespace api
