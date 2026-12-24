// uses-cert: stamp-file GOLD CFFA-619A-E067-F841
/// @file
/// The format: gate, confirmation word, command token, one call, answer.

#include "api/fs_format_endpoint.hpp"

#include "api/api_constants.hpp"
#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/station_codec.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

/// What the format serves.
constexpr Route kFormatRoute{boot::HttpMethod::Post,
    commands::CommandId::FsFormat};

}  // namespace

// uses-cert: stamp GOLD 5319-F7F3-6EFD-03F6
boot::HttpResponse FsFormatEndpoint::handle(const boot::HttpRequest& request)
{
    if (auto refusal = refusalOf(request, kFormatRoute, gate_)) {
        return *refusal;
    }
    const auto word = parseResetWord(request.body);
    if (!word) {
        return requestErrorResponse(BodyRule::AlwaysInvalidJson,
                                    word.error());
    }
    if (*word != kFsFormatConfirmation) {
        return {boot::HttpStatus::BadRequest,
                errorAnswer(tokens::kNotConfirmed)};
    }
    return requestFormat();
}

// uses-cert: stamp GOLD B085-3C6E-0292-5905
boot::HttpResponse FsFormatEndpoint::requestFormat() const
{
    const auto token = dispatcher_.token(commands::CommandId::FsFormat,
                                         commands::Channel::Http);
    if (!token) {
        return forbiddenResponse();
    }
    const auto taken = control_.requestFormat(*token);
    if (!taken) {
        return portFailureResponse(PortDomain::Audio, taken.error());
    }
    return {boot::HttpStatus::Accepted, statusAnswer(tokens::kAccepted)};
}

}  // namespace api
