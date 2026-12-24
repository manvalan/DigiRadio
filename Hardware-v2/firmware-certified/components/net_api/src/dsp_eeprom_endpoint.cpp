// uses-cert: stamp-file GOLD EFD2-537F-1F9F-909D
/// @file
/// The EEPROM of the DSP: gate, token, one call of the port, answer.

#include "api/dsp_eeprom_endpoint.hpp"

#include <cstddef>
#include <string>

#include "api/endpoint_answers.hpp"
#include "api/json_builder.hpp"
#include "api/status_answers.hpp"
#include "api/u14_tokens.hpp"

namespace api {

namespace {

/// What the query serves.
constexpr Route kReportRoute{boot::HttpMethod::Get,
    commands::CommandId::AudioRead};

/// What the request of a read serves.
constexpr Route kReadRoute{boot::HttpMethod::Post,
    commands::CommandId::DspEepromRead};

/// Adds the members that are null until a read has given them.
// uses-cert: stamp GOLD 2544-BCE0-38F8-47AD
void addFindings(JsonBuilder& body, const U14View& view)
{
    if (view.reason) {
        body.addText(kU14ReasonKey,
            kU14ReasonTokens[static_cast<std::size_t>(*view.reason)]);
    } else {
        body.addNull(kU14ReasonKey);
    }
    if (view.signature) {
        body.addUnsigned(kU14SignatureKey,
            std::to_integer<std::uint64_t>(*view.signature));
    } else {
        body.addNull(kU14SignatureKey);
    }
    if (view.observed) {
        body.addUnsigned(kU14CrcKey, view.observed->value());
    } else {
        body.addNull(kU14CrcKey);
    }
}

/// The report as JSON.
// uses-cert: stamp GOLD FB7C-8AE9-7657-7DDB
std::string reportJson(const U14View& view)
{
    JsonBuilder body;
    body.addText(kU14StateKey,
        kU14VerdictTokens[static_cast<std::size_t>(view.state)]);
    body.addText(kU14PhaseKey,
        kU14WorkTokens[static_cast<std::size_t>(view.phase)]);
    addFindings(body, view);
    body.addSigned(kU14DoneKey, view.done.value());
    if (view.checkedAt) {
        body.addSigned(
            kU14CheckedKey, view.checkedAt->fromOrigin().value());
    } else {
        body.addNull(kU14CheckedKey);
    }
    return body.str();
}

}  // namespace

// uses-cert: stamp GOLD 89FD-BF1A-1DCF-BF17
boot::HttpResponse DspEepromEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (request.method == boot::HttpMethod::Post) {
        return read(request);
    }
    return report(request);
}

// uses-cert: stamp GOLD 354A-28C5-7D0B-8129
boot::HttpResponse DspEepromEndpoint::report(
    const boot::HttpRequest& request) const
{
    if (const auto refusal = refusalOf(request, kReportRoute, gate_)) {
        return *refusal;
    }
    const auto view = eeprom_.status();
    if (!view) {
        return portFailureResponse(PortDomain::Audio, view.error());
    }
    return okResponse(reportJson(*view));
}

/// The body is not read: the request says all there is to say.
// uses-cert: stamp GOLD 5627-3ABB-1AA8-CEBB
boot::HttpResponse DspEepromEndpoint::read(const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kReadRoute, gate_)) {
        return *refusal;
    }
    return start(
        dispatcher_.token(kReadRoute.command, commands::Channel::Http));
}

// uses-cert: stamp GOLD 56CB-2F08-C017-275F
boot::HttpResponse DspEepromEndpoint::start(
    const std::optional<platform::ExplicitCommand>& token)
{
    if (!token || !platform::isPersonCommand(token->source())) {
        return forbiddenResponse();
    }
    const auto accepted = eeprom_.read(*token);
    if (!accepted) {
        return portFailureResponse(PortDomain::Audio, accepted.error());
    }
    return okResponse(statusAnswer(kU14StartedToken));
}

}  // namespace api
