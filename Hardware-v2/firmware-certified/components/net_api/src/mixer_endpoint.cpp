// uses-cert: stamp-file GOLD 6B21-44EC-3130-FB93
/// @file
/// The mixer: gate, body, one call of the port, answer.

#include "api/mixer_endpoint.hpp"

#include <optional>
#include <variant>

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

// uses-cert: stamp GOLD 96E0-4C83-7EA2-4E47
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
        return std::visit(FailureAnswer{}, applied.error());
    }
    return okResponse(statusAnswer(tokens::kOk));
}

}  // namespace api
