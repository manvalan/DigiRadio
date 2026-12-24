// uses-cert: stamp-file GOLD 5D52-1FBA-88C1-AC68
/// @file
/// The tuner commands: gate, body, start of listening, one call of the
/// port, answer.

#include "api/tuner_command_endpoints.hpp"

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/long_constants.hpp"
#include "api/station_recall.hpp"
#include "api/status_answers.hpp"
#include "api/tuner_codec.hpp"

namespace api {

namespace {

/// What the three commands serve.
constexpr Route kCommandRoute{boot::HttpMethod::Post,
    commands::CommandId::RadioControl};

}  // namespace

// uses-cert: stamp GOLD 7F11-BD6A-A1BC-1E6E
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
    return tuneTo(*tune);
}

// uses-cert: stamp GOLD C60A-60B4-D495-3965
boot::HttpResponse TunerTuneEndpoint::tuneTo(const TuneRequest &tune)
{
    if (const auto stop = listenStop(listen_, targetOf(tune))) {
        return *stop;
    }
    const auto status = tuner_.tune(tune);
    if (!status) {
        return portFailureResponse(PortDomain::Tuner, status.error());
    }
    listenedOver(listen_);
    return okResponse(serializeTunerStatus(*status));
}

// uses-cert: stamp GOLD 2D5A-46D4-5A5A-E048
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
    return playOn(*play);
}

// uses-cert: stamp GOLD 3F39-F18E-51C9-1A06
boot::HttpResponse TunerPlayEndpoint::playOn(const PlayRequest &play)
{
    if (const auto stop = listenStop(listen_, std::nullopt)) {
        return *stop;
    }
    const auto played = tuner_.play(play);
    if (!played) {
        return portFailureResponse(PortDomain::Tuner, played.error());
    }
    listenedOver(listen_);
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
