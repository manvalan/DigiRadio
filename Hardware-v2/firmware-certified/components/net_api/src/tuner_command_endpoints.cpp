// uses-cert: stamp-file GOLD E95A-507A-7D15-B780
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

// uses-cert: stamp GOLD 8B38-6CAB-7886-C706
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

// uses-cert: stamp GOLD FC90-398C-A036-555A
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

// uses-cert: stamp GOLD 6495-EA8D-9719-73FE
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

// uses-cert: stamp GOLD 24C9-C14E-22CC-39EF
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
// uses-cert: stamp GOLD 8FCB-434B-7B66-9511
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

// uses-cert: stamp GOLD AE1A-219E-638F-56E3
std::optional<boot::HttpResponse> TunerSeekEndpoint::refusal(
    const boot::HttpRequest &request) const
{
    const auto direction = directionOf(request);
    if (!direction) {
        return direction.error();
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD B302-7A8C-505E-2DCC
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
