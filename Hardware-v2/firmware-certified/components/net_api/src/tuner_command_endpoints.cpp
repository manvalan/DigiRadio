// uses-cert: stamp-file GOLD 1718-71E2-0529-CF92
/// @file
/// The tuner commands: gate, body, one call of the port, answer.

#include "api/tuner_command_endpoints.hpp"

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/long_constants.hpp"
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

std::expected<SeekDirection, boot::HttpResponse>
// uses-cert: stamp GOLD F935-6EC7-B80C-7465
TunerSeekEndpoint::directionOf(const boot::HttpRequest &request) const
{
    if (const auto refusal = refusalOf(request, kCommandRoute, gate_)) {
        return std::unexpected(*refusal);
    }
    const auto direction = parseSeekRequest(request.body);
    if (!direction) {
        return std::unexpected(
            requestErrorResponse(BodyRule::ByMember, direction.error()));
    }
    return *direction;
}

// uses-cert: stamp GOLD A646-FC76-23F8-F50B
std::optional<boot::HttpResponse> TunerSeekEndpoint::refusal(
    const boot::HttpRequest &request) const
{
    const auto direction = directionOf(request);
    if (!direction) {
        return direction.error();
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 5053-7D2F-D65D-1786
boot::HttpResponse TunerSeekEndpoint::complete(
    const boot::HttpRequest &request)
{
    const auto direction = directionOf(request);
    if (!direction) {
        return direction.error();
    }
    const auto reached = tuner_.seek(*direction, kSeekDeadline);
    if (!reached) {
        return portFailureResponse(PortDomain::Tuner, reached.error());
    }
    return okResponse(serializeSeekResult(*reached));
}

}  // namespace api
