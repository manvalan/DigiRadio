// uses-cert: stamp-file GOLD 8BE8-D0A3-8C2F-3517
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
// uses-cert: stamp GOLD 6A17-42BF-4CBD-FC6C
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

// uses-cert: stamp GOLD D474-12C8-BB74-8B37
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

// uses-cert: stamp GOLD 2C3F-E354-2FD5-34DB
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

// uses-cert: stamp GOLD E9EC-3839-7C66-BA30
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
