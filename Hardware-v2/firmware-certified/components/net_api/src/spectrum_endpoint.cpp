// uses-cert: stamp-file GOLD DBCF-0C8D-17C3-98BF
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
// uses-cert: stamp GOLD 9F83-C1CC-1402-ABFE
boot::HttpResponse legacyError(boot::HttpStatus status,
                               std::string_view token)
{
    return {status, legacyErrorAnswer(token)};
}

/// The answer to a sweep the port did not start or read.
// uses-cert: stamp GOLD 2446-31AC-ADF7-99F5
boot::HttpResponse sweepFailure(PortFailure failure)
{
    if (failure == PortFailure::Rejected) {
        return legacyError(boot::HttpStatus::InternalError,
                           tokens::kNoResource);
    }
    return portFailureResponse(PortDomain::Spectrum, failure);
}

}  // namespace

// uses-cert: stamp GOLD 1F72-AC59-E904-CB9B
boot::HttpResponse SpectrumEndpoint::handle(const boot::HttpRequest& request)
{
    if (request.method == boot::HttpMethod::Post) {
        return start(request);
    }
    return read(request);
}

// uses-cert: stamp GOLD BC94-0D3F-5F90-50F7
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

// uses-cert: stamp GOLD 10E8-A107-2D8C-1B41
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
