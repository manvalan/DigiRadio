// uses-cert: stamp-file GOLD 419C-C46A-132F-C60B
/// @file
/// The HTTP answers the application endpoints share.

#include "api/endpoint_answers.hpp"

#include <array>
#include <cstddef>
#include <utility>

#include "api/json_keys.hpp"
#include "api/status_answers.hpp"
#include "boot/endpoint_response.hpp"

namespace api {

namespace {

/// Statuses and reason of one port failure.
// uses-cert: stamp GOLD 63BF-AA4C-B18F-A311
struct FailureRow {
    boot::HttpStatus tuner;
    boot::HttpStatus audio;
    std::string_view reason;
};

using boot::HttpStatus;

/// The rows, in the order of PortFailure.
constexpr auto kFailureRows = std::to_array<FailureRow>({
    {HttpStatus::ServiceUnavailable, HttpStatus::ServiceUnavailable,
     tokens::kUnavailable},
    {HttpStatus::ServiceUnavailable, HttpStatus::ServiceUnavailable,
     tokens::kAnalogOff},
    {HttpStatus::Conflict, HttpStatus::Conflict, tokens::kNotBooted},
    {HttpStatus::Conflict, HttpStatus::InternalError, tokens::kTimeout},
    {HttpStatus::Conflict, HttpStatus::Conflict, tokens::kRejected},
    {HttpStatus::NotFound, HttpStatus::NotFound, tokens::kNotFound},
    {HttpStatus::InternalError, HttpStatus::InternalError,
     tokens::kStoreFailed},
});

/// An answer that reports a failure.
// uses-cert: stamp GOLD 8A22-B434-B313-6614
boot::HttpResponse errorResponse(HttpStatus status, std::string_view reason)
{
    return boot::HttpResponse{status, errorAnswer(reason)};
}

}  // namespace

// uses-cert: stamp GOLD 35FC-F975-1991-17F7
std::optional<boot::HttpResponse> refusalOf(const boot::HttpRequest &request,
                                            const Route &route,
                                            const ICommandGate &gate)
{
    if (request.method != route.method) {
        return boot::notServedResponse();
    }
    if (gate.verdict(route.command) != commands::Verdict::Allowed) {
        return forbiddenResponse();
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD B00E-3983-E13F-51C0
std::string_view requestErrorToken(BodyRule rule, ApiError error)
{
    if (rule == BodyRule::AlwaysMissingField) {
        return tokens::kMissingField;
    }
    const bool unreadable =
        error == ApiError::InvalidJson || error == ApiError::TooLarge;
    if (rule == BodyRule::AlwaysInvalidJson || unreadable) {
        return tokens::kInvalidJson;
    }
    return tokens::kMissingField;
}

// uses-cert: stamp GOLD 3705-03DC-198A-0165
boot::HttpResponse requestErrorResponse(BodyRule rule, ApiError error)
{
    return errorResponse(HttpStatus::BadRequest,
                         requestErrorToken(rule, error));
}

// uses-cert: stamp GOLD 7A8A-7EE4-8B7F-F276
boot::HttpResponse portFailureResponse(PortDomain domain, PortFailure failure)
{
    const FailureRow &row = kFailureRows[static_cast<std::size_t>(failure)];
    return errorResponse(
        domain == PortDomain::Tuner ? row.tuner : row.audio, row.reason);
}

// uses-cert: stamp GOLD B5D2-AE43-CDF0-1822
boot::HttpResponse forbiddenResponse()
{
    return errorResponse(HttpStatus::Forbidden, tokens::kForbidden);
}

// uses-cert: stamp GOLD 7E7D-1B9C-AA69-8540
boot::HttpResponse okResponse(std::string body)
{
    return boot::HttpResponse{HttpStatus::Ok, std::move(body)};
}

}  // namespace api
