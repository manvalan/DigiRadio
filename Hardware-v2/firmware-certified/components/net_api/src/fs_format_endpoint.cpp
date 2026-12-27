// uses-cert: stamp-file GOLD 0F7D-6245-3C99-0E30
/// @file
/// The format: gate, confirmation word, command token, one call, answer.

#include "api/fs_format_endpoint.hpp"

#include <array>
#include <string_view>
#include <utility>

#include "api/api_constants.hpp"
#include "api/endpoint_answers.hpp"
#include "api/fs_format_tokens.hpp"
#include "api/json_keys.hpp"
#include "api/station_codec.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

/// What the format serves.
constexpr Route kFormatRoute{boot::HttpMethod::Post,
    commands::CommandId::FsFormat};

/// The answer to one refusal of the format.
// uses-cert: stamp GOLD D008-1E31-211D-1235
struct RefusalAnswer {
    /// The status of the answer.
    boot::HttpStatus status;
    /// The reason in its body.
    std::string_view reason;
};

/// The answers, in the order of FsFormatRefusal.
constexpr std::array<RefusalAnswer, kFsFormatRefusals> kRefusalAnswers{{
    {boot::HttpStatus::Forbidden, tokens::kForbidden},
    {boot::HttpStatus::ServiceUnavailable, tokens::kUnavailable},
    {boot::HttpStatus::Conflict, tokens::kVolumeMounted},
    {boot::HttpStatus::Conflict, tokens::kAlreadyRunning},
    {boot::HttpStatus::Conflict, tokens::kOtaInProgress},
    {boot::HttpStatus::Conflict, tokens::kBatteryLow},
}};

/// The answer to the refusal.
// uses-cert: stamp GOLD 54D8-02D6-6D1F-C284
boot::HttpResponse refusalAnswer(FsFormatRefusal why)
{
    const RefusalAnswer& answer = kRefusalAnswers[std::to_underlying(why)];
    return {answer.status, errorAnswer(answer.reason)};
}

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

// uses-cert: stamp GOLD 0BF1-5C84-9763-3322
boot::HttpResponse FsFormatEndpoint::requestFormat() const
{
    const auto token = dispatcher_.token(commands::CommandId::FsFormat,
                                         commands::Channel::Http);
    if (!token) {
        return forbiddenResponse();
    }
    const auto taken = control_.requestFormat(*token);
    if (!taken) {
        return refusalAnswer(taken.error());
    }
    return {boot::HttpStatus::Accepted, statusAnswer(tokens::kAccepted)};
}

}  // namespace api
