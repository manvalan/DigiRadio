// uses-cert: stamp-file GOLD C878-8E3A-1C7E-0027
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

/// A held sound is answered as every route does; a refusal of the mixer by
/// its name.
// uses-cert: stamp GOLD F8C9-A6D4-6EBE-4E89
boot::HttpResponse refusedResponse(dsp::MixerRefusal refusal)
{
    if (const auto held = heldFailureOf(refusal)) {
        return portFailureResponse(PortDomain::Audio, *held);
    }
    return {boot::HttpStatus::Conflict,
            legacyErrorAnswer(dsp::nameOf(refusal))};
}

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

// uses-cert: stamp GOLD A732-0FF7-CE08-D92D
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
        return refusedResponse(applied.error());
    }
    return okResponse(statusAnswer(tokens::kOk));
}

}  // namespace api
