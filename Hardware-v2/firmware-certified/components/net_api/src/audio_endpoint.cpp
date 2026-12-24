// uses-cert: stamp-file GOLD 2CEC-6406-BB4D-513A
/// @file
/// The audio profile: gate, body, one call of the port, answer.

#include "api/audio_endpoint.hpp"

#include "api/audio_codec.hpp"
#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

/// What the query serves.
constexpr Route kReadRoute{boot::HttpMethod::Get,
    commands::CommandId::AudioRead};

/// What the change serves.
constexpr Route kWriteRoute{boot::HttpMethod::Put,
    commands::CommandId::AudioWrite};

}  // namespace

// uses-cert: stamp GOLD D283-03E6-C69B-107F
boot::HttpResponse AudioProfileEndpoint::handle(
    const boot::HttpRequest &request)
{
    if (request.method == boot::HttpMethod::Put) {
        return write(request);
    }
    return read(request);
}

// uses-cert: stamp GOLD 9C88-0F49-5120-38F5
boot::HttpResponse AudioProfileEndpoint::read(
    const boot::HttpRequest &request) const
{
    if (const auto refusal = refusalOf(request, kReadRoute, gate_)) {
        return *refusal;
    }
    const auto profile = audio_.profile();
    if (!profile) {
        return portFailureResponse(PortDomain::Audio, profile.error());
    }
    return okResponse(serializeAudioProfile(*profile));
}

// uses-cert: stamp GOLD 9E0B-313C-DAC9-1ADB
boot::HttpResponse AudioProfileEndpoint::write(
    const boot::HttpRequest &request)
{
    if (const auto refusal = refusalOf(request, kWriteRoute, gate_)) {
        return *refusal;
    }
    const auto profile = parseAudioProfile(request.body);
    if (!profile) {
        return requestErrorResponse(BodyRule::ByMember, profile.error());
    }
    const auto applied = audio_.apply(*profile);
    if (!applied) {
        return portFailureResponse(PortDomain::Audio, applied.error());
    }
    return okResponse(statusAnswer(tokens::kSaved));
}

}  // namespace api
