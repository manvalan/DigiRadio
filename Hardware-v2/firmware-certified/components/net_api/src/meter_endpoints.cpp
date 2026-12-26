// uses-cert: stamp-file GOLD 8D3C-991E-A781-FAB3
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

// uses-cert: stamp GOLD C1CB-EFF8-B3D5-001F
boot::HttpResponse LevelsEndpoint::handle(const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kReadRoute, gate_)) {
        return *refusal;
    }
    const auto levels = port_.levels();
    if (levels) {
        return okResponse(serializeLevels(*levels));
    }
    if (levels.error() == PortFailure::AnalogOff
        || levels.error() == PortFailure::Warming) {
        return portFailureResponse(PortDomain::Audio, levels.error());
    }
    return {boot::HttpStatus::InternalError,
            errorAnswer(tokens::kDspFailed)};
}

// uses-cert: stamp GOLD FD41-65EE-5F75-7754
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
