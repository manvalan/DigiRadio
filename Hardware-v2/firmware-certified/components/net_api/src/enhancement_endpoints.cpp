// uses-cert: stamp-file GOLD 7344-5B00-7A50-A21F
/// @file
/// The enhancement routes: gate, body, one call of the port, answer.
#include "api/enhancement_endpoints.hpp"

#include "api/dsp_answers.hpp"
#include "api/endpoint_answers.hpp"
#include "api/enhancement_codec.hpp"
#include "api/json_keys.hpp"
#include "api/status_answers.hpp"

namespace api {
namespace {

/// What every one of these routes serves.
constexpr Route kChangeRoute{boot::HttpMethod::Post,
                             commands::CommandId::AudioWrite};

/// The answer of a change of the sound.
// uses-cert: stamp GOLD C90B-AB9C-0324-3FC2
boot::HttpResponse changeAnswer(const std::expected<void, PortFailure>& done)
{
    if (!done) {
        return dspFailureResponse(done.error());
    }
    return okResponse(statusAnswer(tokens::kSaved));
}

}  // namespace

// uses-cert: stamp GOLD 421B-373A-3625-DD5F
boot::HttpResponse EnhanceEndpoint::handle(const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kChangeRoute, gate_)) {
        return *refusal;
    }
    const auto level = parseEnhanceLevel(request.body);
    if (!level) {
        return requestErrorResponse(BodyRule::ByMember, level.error());
    }
    return changeAnswer(port_.setLevel(kind_, *level));
}

// uses-cert: stamp GOLD 986C-BC08-8E95-6051
boot::HttpResponse BeepEndpoint::handle(const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kChangeRoute, gate_)) {
        return *refusal;
    }
    const auto state = parseBeep(request.body);
    if (!state) {
        return requestErrorResponse(BodyRule::ByMember, state.error());
    }
    return changeAnswer(port_.setBeep(*state));
}

// uses-cert: stamp GOLD 1D93-62B1-BF9A-A074
boot::HttpResponse AudioResetEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kChangeRoute, gate_)) {
        return *refusal;
    }
    return changeAnswer(port_.resetProfile());
}

}  // namespace api
