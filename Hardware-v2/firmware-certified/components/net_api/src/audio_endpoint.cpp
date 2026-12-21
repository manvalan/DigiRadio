// uses-cert: stamp-file GOLD 7C15-D89E-B2E9-C7C4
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

// uses-cert: stamp GOLD 657D-BDAB-7592-302A
boot::HttpResponse AudioProfileEndpoint::handle(
    const boot::HttpRequest &request)
{
    if (request.method == boot::HttpMethod::Put) {
        return write(request);
    }
    return read(request);
}

// uses-cert: stamp GOLD 9A14-6ED6-72BC-3597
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

// uses-cert: stamp GOLD 71E2-10B6-2CC7-02A2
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
