// uses-cert: stamp-file GOLD CAC6-CB9A-39E7-4D3A
/// @file
/// The mixer: gate, body, one call of the port, answer.

#include "api/mixer_endpoint.hpp"

#include <optional>

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/mixer_codec.hpp"
#include "api/status_answers.hpp"
#include "dsp/mixer_names.hpp"

namespace api {

namespace {

/// What the query serves.
constexpr Route kReadRoute{boot::HttpMethod::Get,
    commands::CommandId::AudioRead};

/// What the change serves.
constexpr Route kWriteRoute{boot::HttpMethod::Put,
    commands::CommandId::AudioWrite};

}  // namespace

// uses-cert: stamp GOLD 53EF-B00A-B885-3518
boot::HttpResponse MixerEndpoint::handle(const boot::HttpRequest& request)
{
    return request.method == boot::HttpMethod::Put ? write(request)
                                                   : read(request);
}

// uses-cert: stamp GOLD C62F-77A7-BBBE-F3BA
boot::HttpResponse MixerEndpoint::read(
    const boot::HttpRequest& request) const
{
    if (const auto refusal = refusalOf(request, kReadRoute, gate_)) {
        return *refusal;
    }
    const auto vu = ports_.meters.vu();
    return okResponse(serializeMixer(ports_.mixer.view(),
        vu ? std::optional{*vu} : std::nullopt));
}

// uses-cert: stamp GOLD A426-BD60-44F5-5EBB
boot::HttpResponse MixerEndpoint::write(const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kWriteRoute, gate_)) {
        return *refusal;
    }
    const auto changes = parseMixerChanges(request.body);
    if (!changes) {
        return requestErrorResponse(BodyRule::ByMember, changes.error());
    }
    const auto applied = ports_.mixer.apply(*changes);
    if (!applied) {
        return {boot::HttpStatus::Conflict,
                legacyErrorAnswer(dsp::nameOf(applied.error()))};
    }
    return okResponse(statusAnswer(tokens::kOk));
}

}  // namespace api
