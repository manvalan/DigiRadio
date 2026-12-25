// uses-cert: stamp-file GOLD 3B84-6F7B-2493-6E33
/// @file
/// The mixer: gate, body, one call of the port, answer.

#include "api/mixer_endpoint.hpp"

#include <optional>
#include <variant>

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

/// The answer to each kind of change not made.
// uses-cert: stamp GOLD DA9B-210E-6400-A294
struct FailureAnswer {
    /// 409 with the name of the refusal.
    // uses-cert: stamp GOLD D9E5-296F-3A6E-EB13
    boot::HttpResponse operator()(dsp::MixerRefusal refusal) const
    {
        return {boot::HttpStatus::Conflict,
                legacyErrorAnswer(dsp::nameOf(refusal))};
    }

    /// The answer every audio route gives for this failure.
    // uses-cert: stamp GOLD 67FC-B977-639D-62FE
    boot::HttpResponse operator()(PortFailure failure) const
    {
        return portFailureResponse(PortDomain::Audio, failure);
    }
};

}  // namespace

// uses-cert: stamp GOLD 7297-9720-0503-B8C8
boot::HttpResponse MixerEndpoint::handle(const boot::HttpRequest& request)
{
    return request.method == boot::HttpMethod::Put ? write(request)
                                                   : read(request);
}

// uses-cert: stamp GOLD 6C41-574A-AF85-95DC
boot::HttpResponse MixerEndpoint::read(
    const boot::HttpRequest& request) const
{
    if (const auto refusal = refusalOf(request, kReadRoute, gate_)) {
        return *refusal;
    }
    return okResponse(shown().str());
}

// uses-cert: stamp GOLD 1374-5E0A-0B19-F2AD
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
// uses-cert: stamp GOLD 56C3-9254-1D6B-643E
boot::HttpResponse MixerEndpoint::refused(const MixerFailure& failure) const
{
    const auto* port = std::get_if<PortFailure>(&failure);
    const auto reason = port ? heldReasonOf(*port) : std::nullopt;
    if (!reason) {
        return std::visit(FailureAnswer{}, failure);
    }
    JsonBuilder body = soundHeldBody(*reason);
    body.addObject(keys::kMixer, shown());
    return {boot::HttpStatus::Conflict, body.str()};
}

/// The mixer and its meters as GET gives them.
// uses-cert: stamp GOLD 3648-0518-F1C3-E07C
JsonBuilder MixerEndpoint::shown() const
{
    const auto vu = ports_.meters.vu();
    return mixerBody(
        ports_.mixer.view(), vu ? std::optional{*vu} : std::nullopt);
}

}  // namespace api
