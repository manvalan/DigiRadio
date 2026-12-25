// uses-cert: stamp-file GOLD BBDA-EE5B-4F24-D041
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

// uses-cert: stamp GOLD 3238-712A-99D6-8480
boot::HttpResponse MixerEndpoint::handle(const boot::HttpRequest& request)
{
    return request.method == boot::HttpMethod::Put ? write(request)
                                                   : read(request);
}

// uses-cert: stamp GOLD F747-50ED-36BF-5C35
boot::HttpResponse MixerEndpoint::read(
    const boot::HttpRequest& request) const
{
    if (const auto refusal = refusalOf(request, kReadRoute, gate_)) {
        return *refusal;
    }
    return okResponse(shown().str());
}

// uses-cert: stamp GOLD F687-6F7C-1182-59A5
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
    if (applied) {
        return okResponse(statusAnswer(tokens::kOk));
    }
    const auto held = heldFailureOf(applied.error());
    return held ? heldMixerResponse(*held, shown())
                : refusedResponse(applied.error());
}

/// The mixer and its meters as GET gives them.
// uses-cert: stamp GOLD FF1B-323F-A882-6AF9
JsonBuilder MixerEndpoint::shown() const
{
    const auto vu = ports_.meters.vu();
    return mixerBody(
        ports_.mixer.view(), vu ? std::optional{*vu} : std::nullopt);
}

}  // namespace api
