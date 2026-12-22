// uses-cert: stamp-file GOLD 0006-094D-7A74-1AF4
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
// uses-cert: stamp GOLD E70B-19FD-E5AA-4CC4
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
// uses-cert: stamp GOLD AC55-DBD5-EC16-DBC1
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

// uses-cert: stamp GOLD 56F9-BAE0-5790-2DA4
boot::HttpResponse DspEepromEndpoint::handle(
    const boot::HttpRequest& request)
{
    if (request.method == boot::HttpMethod::Post) {
        return read(request);
    }
    return report(request);
}

// uses-cert: stamp GOLD 1E63-BB70-E6C5-A67E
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
// uses-cert: stamp GOLD FCEB-2AC5-B80D-A6BD
boot::HttpResponse DspEepromEndpoint::read(const boot::HttpRequest& request)
{
    if (const auto refusal = refusalOf(request, kReadRoute, gate_)) {
        return *refusal;
    }
    const auto token =
        dispatcher_.token(kReadRoute.command, commands::Channel::Http);
    if (!token) {
        return forbiddenResponse();
    }
    const auto accepted = eeprom_.read(*token);
    if (!accepted) {
        return portFailureResponse(PortDomain::Audio, accepted.error());
    }
    return okResponse(statusAnswer(kU14StartedToken));
}

}  // namespace api
