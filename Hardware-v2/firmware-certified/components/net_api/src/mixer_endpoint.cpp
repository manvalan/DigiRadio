// uses-cert: stamp-file GOLD C69B-65C4-90B4-0806
/// @file
/// The mixer: gate, body, one call of the port, answer.

#include "api/mixer_endpoint.hpp"

#include <optional>

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/mixer_codec.hpp"
#include "api/mixer_keys.hpp"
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

// uses-cert: stamp GOLD B478-8755-B235-FE0E
boot::HttpResponse MixerEndpoint::handle(const boot::HttpRequest& request)
{
    return request.method == boot::HttpMethod::Put ? write(request)
                                                   : read(request);
}

// uses-cert: stamp GOLD 9B62-D35D-C065-C862
boot::HttpResponse MixerEndpoint::read(
    const boot::HttpRequest& request) const
{
    if (const auto refusal = refusalOf(request, kReadRoute, gate_)) {
        return *refusal;
    }
    return okResponse(shown().str());
}

// uses-cert: stamp GOLD 2657-A7E4-E08F-1CA2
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
        return refused(applied.error());
    }
    return okResponse(statusAnswer(tokens::kOk));
}

/// A held sound also shows the mixer: part of the request may be made.
// uses-cert: stamp GOLD A5C3-BD93-997D-16B3
boot::HttpResponse MixerEndpoint::refused(dsp::MixerRefusal refusal) const
{
    const auto held = heldFailureOf(refusal);
    const auto reason = held ? heldReasonOf(*held) : std::nullopt;
    if (!reason) {
        return refusedResponse(refusal);
    }
    JsonBuilder body = soundHeldBody(*reason);
    body.addObject(keys::kMixer, shown());
    return {boot::HttpStatus::Conflict, body.str()};
}

/// The mixer and its meters as GET gives them.
// uses-cert: stamp GOLD 5B6B-B5EB-D8DD-7272
JsonBuilder MixerEndpoint::shown() const
{
    const auto vu = ports_.meters.vu();
    return mixerBody(
        ports_.mixer.view(), vu ? std::optional{*vu} : std::nullopt);
}

}  // namespace api
