// uses-cert: stamp-file GOLD AE25-9091-9B87-8953
/// @file
/// The reset: gate, confirmation word, one call of the port, answer.

#include "api/station_reset_endpoint.hpp"

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/station_answers.hpp"
#include "api/station_codec.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

/// What the reset serves.
constexpr Route kResetRoute{boot::HttpMethod::Post,
    commands::CommandId::StationsWrite};

}  // namespace

// uses-cert: stamp GOLD A811-2473-3781-DC5E
boot::HttpResponse StationsResetEndpoint::handle(
    const boot::HttpRequest &request)
{
    if (auto refusal = refusalOf(request, kResetRoute, gate_)) {
        return *refusal;
    }
    const auto word = parseResetWord(request.body);
    if (!word) {
        return requestErrorResponse(BodyRule::AlwaysInvalidJson,
                                    word.error());
    }
    const auto confirmation = svc::ResetConfirmation::make(*word);
    if (!confirmation) {
        return stationRefusal(StationChange::Edit, confirmation.error());
    }
    const auto done = reset_.resetUnreadable(*confirmation);
    if (!done) {
        return stationRefusal(StationChange::Edit, done.error());
    }
    return okResponse(statusAnswer(tokens::kReset));
}

}  // namespace api
