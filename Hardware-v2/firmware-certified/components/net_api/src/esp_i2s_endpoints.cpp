// uses-cert: stamp-file GOLD 7907-7176-5F94-00FD
/// @file
/// The option routes: gate, consent, token, one store, answer.
#include "api/esp_i2s_endpoints.hpp"

#include <optional>

#include "api/endpoint_answers.hpp"
#include "api/esp_i2s_codec.hpp"
#include "api/json_keys.hpp"
#include "api/status_answers.hpp"

namespace api {
namespace {

/// What the query serves.
constexpr Route kQueryRoute{boot::HttpMethod::Get,
                            commands::CommandId::Status};

/// What the writes serve.
constexpr Route kSwitchRoute{boot::HttpMethod::Post,
                             commands::CommandId::BoardOptionWrite};

/// The answer that stops an "on" without the word; nothing when it has it.
// uses-cert: stamp GOLD D113-A44D-0388-CB5F
std::optional<boot::HttpResponse> unconfirmed(std::string_view body)
{
    const auto consent = parseEspI2sConsent(body);
    if (!consent) {
        return requestErrorResponse(BodyRule::ByMember, consent.error());
    }
    if (*consent == EspI2sConsent::Missing) {
        return boot::HttpResponse{boot::HttpStatus::Conflict,
                                  errorAnswer(tokens::kNotConfirmed)};
    }
    return std::nullopt;
}

}  // namespace

// uses-cert: stamp GOLD C0B3-AF18-8BD3-AFB6
boot::HttpResponse EspI2sQueryEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kQueryRoute, gate_)) {
        return *refusal;
    }
    const auto view = option_.setting();
    if (!view) {
        return portFailureResponse(PortDomain::System, view.error());
    }
    return okResponse(serializeEspI2s(*view));
}

// uses-cert: stamp GOLD 7D63-49B3-1546-00BC
boot::HttpResponse EspI2sSwitchEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kSwitchRoute, ports_.gate)) {
        return *refusal;
    }
    if (wanted_ == dsp::Esp32I2s::On) {
        if (const auto stopped = unconfirmed(request.body)) {
            return *stopped;
        }
    }
    const auto command = ports_.dispatcher.token(kSwitchRoute.command,
                                                 commands::Channel::Http);
    if (!command) {
        return forbiddenResponse();
    }
    return store(*command);
}

// uses-cert: stamp GOLD 3C35-34B9-83D7-8162
boot::HttpResponse EspI2sSwitchEndpoint::store(
    const platform::ExplicitCommand& command)
{
    const auto view = ports_.option.setting();
    if (!view) {
        return portFailureResponse(PortDomain::System, view.error());
    }
    const auto done = ports_.option.store(command, wanted_);
    if (!done) {
        return portFailureResponse(PortDomain::System, done.error());
    }
    const RestartNeed restart = view->applied.value == wanted_
                                    ? RestartNeed::NotNeeded
                                    : RestartNeed::Needed;
    return okResponse(serializeEspI2sStored(restart));
}

}  // namespace api
