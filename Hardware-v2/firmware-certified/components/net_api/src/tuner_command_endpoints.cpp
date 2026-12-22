// uses-cert: stamp-file GOLD 562F-196E-109E-81DF
/// @file
/// The tuner commands: gate, body, one call of the port, answer.

#include "api/tuner_command_endpoints.hpp"

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/status_answers.hpp"
#include "api/tuner_codec.hpp"

namespace api {

namespace {

/// What the three commands serve.
constexpr Route kCommandRoute{boot::HttpMethod::Post,
    commands::CommandId::RadioControl};

}  // namespace

// uses-cert: stamp GOLD E018-E2F6-F82B-B241
boot::HttpResponse TunerTuneEndpoint::handle(
    const boot::HttpRequest &request)
{
    if (const auto refusal = refusalOf(request, kCommandRoute, gate_)) {
        return *refusal;
    }
    const auto tune = parseTuneRequest(request.body);
    if (!tune) {
        return requestErrorResponse(BodyRule::AlwaysInvalidJson, tune.error());
    }
    const auto status = tuner_.tune(*tune);
    if (!status) {
        return portFailureResponse(PortDomain::Tuner, status.error());
    }
    return okResponse(serializeTunerStatus(*status));
}

// uses-cert: stamp GOLD C686-9450-503E-742C
boot::HttpResponse TunerPlayEndpoint::handle(
    const boot::HttpRequest &request)
{
    if (const auto refusal = refusalOf(request, kCommandRoute, gate_)) {
        return *refusal;
    }
    const auto play = parsePlayRequest(request.body);
    if (!play) {
        return requestErrorResponse(BodyRule::AlwaysInvalidJson, play.error());
    }
    const auto played = tuner_.play(*play);
    if (!played) {
        return portFailureResponse(PortDomain::Tuner, played.error());
    }
    return okResponse(statusAnswer(tokens::kPlaying));
}

// uses-cert: stamp GOLD 5BD9-628D-034C-7ED6
boot::HttpResponse TunerSeekEndpoint::handle(
    const boot::HttpRequest &request)
{
    if (const auto refusal = refusalOf(request, kCommandRoute, gate_)) {
        return *refusal;
    }
    const auto direction = parseSeekRequest(request.body);
    if (!direction) {
        return requestErrorResponse(BodyRule::ByMember, direction.error());
    }
    const auto reached = tuner_.seek(*direction);
    if (!reached) {
        return portFailureResponse(PortDomain::Tuner, reached.error());
    }
    return okResponse(serializeSeekResult(*reached));
}

}  // namespace api
