// uses-cert: stamp-file GOLD BB2E-72C4-9213-6D8F
/// @file
/// Scenes, equalizer and outputs.

#include "api/sound_v6_endpoints.hpp"

#include <optional>
#include <variant>

#include "api/endpoint_answers.hpp"
#include "api/equalizer_codec.hpp"
#include "api/json_keys.hpp"
#include "api/sound_v6_keys.hpp"
#include "dsp/mixer_names.hpp"
#include "api/output_codec.hpp"
#include "api/scene_mixer_codec.hpp"
#include "api/scene_shelf_codec.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

/// What a query of these routes serves.
constexpr Route kQuery{boot::HttpMethod::Get, commands::CommandId::AudioRead};

/// The write a request of that method serves.
// uses-cert: stamp GOLD 48CC-80EB-8710-420C
Route writing(boot::HttpMethod method)
{
    return {method, commands::CommandId::AudioWrite};
}

/// The refusal of an input names it too.
// uses-cert: stamp GOLD 6E28-C1E4-F174-E16D
boot::HttpResponse inputResponse(SoundRefusal refusal, dsp::MixerInput input)
{
    JsonBuilder body;
    body.addText(keys::kError, nameOf(refusal));
    body.addText(keys::kInput, dsp::nameOf(input));
    return {boot::HttpStatus::Conflict, body.str()};
}

/// A held sound is answered as every route does, the rest by its name.
// uses-cert: stamp GOLD 25AF-C32A-E278-A340
boot::HttpResponse refusedResponse(SoundRefusal refusal)
{
    if (const auto held = heldFailureOf(refusal)) {
        return portFailureResponse(PortDomain::Audio, *held);
    }
    if (const auto input = unavailableInputOf(refusal)) {
        return inputResponse(refusal, *input);
    }
    return {boot::HttpStatus::Conflict, legacyErrorAnswer(nameOf(refusal))};
}

/// The answer to a body that cannot be taken.
// uses-cert: stamp GOLD 7EAF-F0E4-2327-8A7D
boot::HttpResponse bodyResponse(const BodyFailure& failure)
{
    if (const auto* error = std::get_if<ApiError>(&failure)) {
        return requestErrorResponse(BodyRule::ByMember, *error);
    }
    return refusedResponse(std::get<SoundRefusal>(failure));
}

/// The answer to what a port did.
// uses-cert: stamp GOLD 7BFE-336B-43F8-EA63
boot::HttpResponse doneResponse(
    const std::expected<void, SoundRefusal>& done)
{
    return done ? okResponse(statusAnswer(tokens::kOk))
                : refusedResponse(done.error());
}

/// Parses the body and hands it to the port.
template <typename Command, typename Carry>
// uses-cert: stamp GOLD 0279-89AC-69FD-1DA8
boot::HttpResponse carried(const Parsed<Command>& parsed, Carry carry)
{
    if (!parsed) {
        return bodyResponse(parsed.error());
    }
    return doneResponse(carry(*parsed));
}

}  // namespace

// uses-cert: stamp GOLD 419B-AB03-7518-1E68
boot::HttpResponse SceneMixerEndpoint::handle(
    const boot::HttpRequest& request)
{
    const bool writes = request.method == boot::HttpMethod::Put;
    const Route route = writes ? writing(request.method) : kQuery;
    if (const auto refusal = refusalOf(request, route, gate_)) {
        return *refusal;
    }
    return writes ? write(request) : read();
}

// uses-cert: stamp GOLD F58E-A8B6-A8C7-5712
boot::HttpResponse SceneMixerEndpoint::read() const
{
    return okResponse(shown().str());
}

// uses-cert: stamp GOLD 29FF-05B8-E2CA-D1F7
boot::HttpResponse SceneMixerEndpoint::write(const boot::HttpRequest& request)
{
    const auto changes = parseSceneChanges(request.body);
    if (!changes) {
        return bodyResponse(changes.error());
    }
    const auto done = ports_.mixer.apply(*changes);
    return done ? okResponse(statusAnswer(tokens::kOk))
                : refused(done.error());
}

/// A held sound also shows the mixer: part of the request may be made.
// uses-cert: stamp GOLD 6BE4-568A-D8D8-782D
boot::HttpResponse SceneMixerEndpoint::refused(SoundRefusal refusal) const
{
    const auto held = heldFailureOf(refusal);
    return held ? heldMixerResponse(*held, shown())
                : refusedResponse(refusal);
}

/// The mixer and its meters as GET gives them.
// uses-cert: stamp GOLD 2F26-D0B7-31F6-9E43
JsonBuilder SceneMixerEndpoint::shown() const
{
    const auto vu = ports_.meters.vu();
    return sceneMixerBody(
        ports_.mixer.view(), vu ? std::optional{*vu} : std::nullopt);
}

// uses-cert: stamp GOLD 2CD5-F47E-A981-E90B
boot::HttpResponse SceneShelfEndpoint::handle(
    const boot::HttpRequest& request)
{
    const bool reads = request.method == boot::HttpMethod::Get;
    const Route route = reads ? kQuery : writing(request.method);
    if (const auto refusal = refusalOf(request, route, gate_)) {
        return *refusal;
    }
    if (reads) {
        return okResponse(serializeSceneShelf(mixer_.scenes()));
    }
    if (request.method == boot::HttpMethod::Post) {
        return recall(request);
    }
    return request.method == boot::HttpMethod::Put ? save(request)
                                                   : clear(request);
}

// uses-cert: stamp GOLD 878E-5CBF-75B0-7D4C
boot::HttpResponse SceneShelfEndpoint::recall(
    const boot::HttpRequest& request)
{
    return carried(parseSceneRecall(request.body),
        [this](const auto& scene) { return mixer_.recall(scene); });
}

// uses-cert: stamp GOLD 79D3-021D-16A5-024B
boot::HttpResponse SceneShelfEndpoint::save(const boot::HttpRequest& request)
{
    return carried(parseSceneSlot(request.body),
        [this](const auto& slot) { return mixer_.save(slot); });
}

// uses-cert: stamp GOLD 9CF3-4E02-F88B-9C86
boot::HttpResponse SceneShelfEndpoint::clear(const boot::HttpRequest& request)
{
    return carried(parseSceneSlot(request.body),
        [this](const auto& slot) { return mixer_.clear(slot); });
}

// uses-cert: stamp GOLD 541F-E0C4-B5BF-DBA2
boot::HttpResponse EqualizerEndpoint::handle(const boot::HttpRequest& request)
{
    const bool reads = request.method == boot::HttpMethod::Get;
    const Route route = reads ? kQuery : writing(request.method);
    if (const auto refusal = refusalOf(request, route, gate_)) {
        return *refusal;
    }
    if (reads) {
        return okResponse(serializeEqualizer(equalizer_.view()));
    }
    if (request.method == boot::HttpMethod::Put) {
        return play(request);
    }
    return request.method == boot::HttpMethod::Post ? save(request)
                                                    : clear(request);
}

// uses-cert: stamp GOLD CAF4-B0E4-B064-4010
boot::HttpResponse EqualizerEndpoint::play(const boot::HttpRequest& request)
{
    return carried(parseEqualizerChoice(request.body),
        [this](const EqualizerChoice& choice) {
            if (const auto* preset = std::get_if<dsp::PresetId>(&choice)) {
                return equalizer_.recall(*preset);
            }
            return equalizer_.shape(std::get<dsp::EqCurve>(choice));
        });
}

// uses-cert: stamp GOLD 9DB1-0F45-1803-F15E
boot::HttpResponse EqualizerEndpoint::save(const boot::HttpRequest& request)
{
    return carried(parseEqualizerSave(request.body),
        [this](const EqualizerSave& wanted) {
            return equalizer_.save(wanted.slot, wanted.name);
        });
}

// uses-cert: stamp GOLD CD22-090F-590B-4707
boot::HttpResponse EqualizerEndpoint::clear(const boot::HttpRequest& request)
{
    return carried(parseEqualizerSlot(request.body),
        [this](const auto& slot) { return equalizer_.clear(slot); });
}

// uses-cert: stamp GOLD 7B40-48D2-9D42-E617
boot::HttpResponse OutputEndpoint::handle(const boot::HttpRequest& request)
{
    const bool writes = request.method == boot::HttpMethod::Put;
    const Route route = writes ? writing(request.method) : kQuery;
    if (const auto refusal = refusalOf(request, route, gate_)) {
        return *refusal;
    }
    return writes ? write(request)
                  : okResponse(serializeOutput(outputs_.view(output_)));
}

// uses-cert: stamp GOLD 0CC4-3C33-EED6-15C4
boot::HttpResponse OutputEndpoint::write(const boot::HttpRequest& request)
{
    return carried(parseOutputChange(output_, request.body),
        [this](const OutputChange& change) {
            return outputs_.apply(output_, change);
        });
}

}  // namespace api
