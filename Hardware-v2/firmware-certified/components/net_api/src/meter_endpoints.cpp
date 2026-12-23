// uses-cert: stamp-file GOLD 4743-AB71-689B-FE15
/// @file
/// The meter routes: gate, one read of the cache, answer.
#include "api/meter_endpoints.hpp"

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/meter_codec.hpp"
#include "api/status_answers.hpp"

namespace api {
namespace {

/// What both reads serve.
constexpr Route kReadRoute{boot::HttpMethod::Get,
                           commands::CommandId::DspRead};

}  // namespace

// uses-cert: stamp GOLD 13F0-1256-8FAF-EF99
boot::HttpResponse LevelsEndpoint::handle(const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kReadRoute, gate_)) {
        return *refusal;
    }
    const auto levels = port_.levels();
    if (levels) {
        return okResponse(serializeLevels(*levels));
    }
    if (levels.error() == PortFailure::AnalogOff) {
        return portFailureResponse(PortDomain::Audio, levels.error());
    }
    return {boot::HttpStatus::InternalError,
            errorAnswer(tokens::kDspFailed)};
}

// uses-cert: stamp GOLD E117-C537-EE9D-DE5E
boot::HttpResponse VuEndpoint::handle(const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kReadRoute, gate_)) {
        return *refusal;
    }
    const auto vu = port_.vu();
    if (vu) {
        return okResponse(serializeVu(*vu));
    }
    if (vu.error() == PortFailure::AnalogOff) {
        return portFailureResponse(PortDomain::Audio, vu.error());
    }
    return okResponse(legacyErrorAnswer(tokens::kDspUnavailable));
}

}  // namespace api
