// uses-cert: stamp-file GOLD F0C1-F0C8-C2CC-C44E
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
// uses-cert: stamp GOLD A9DD-A4AB-5228-27A5
struct FailureRow {
    boot::HttpStatus tuner;
    boot::HttpStatus audio;
    boot::HttpStatus tunerStatus;
    std::string_view reason;
};

using boot::HttpStatus;

/// The rows, in the order of PortFailure.
constexpr auto kFailureRows = std::to_array<FailureRow>({
    {HttpStatus::ServiceUnavailable, HttpStatus::ServiceUnavailable,
     HttpStatus::ServiceUnavailable, tokens::kUnavailable},
    {HttpStatus::ServiceUnavailable, HttpStatus::ServiceUnavailable,
     HttpStatus::ServiceUnavailable, tokens::kAnalogOff},
    {HttpStatus::Conflict, HttpStatus::Conflict, HttpStatus::InternalError,
     tokens::kNotBooted},
    {HttpStatus::Conflict, HttpStatus::InternalError,
     HttpStatus::InternalError, tokens::kTimeout},
    {HttpStatus::Conflict, HttpStatus::Conflict, HttpStatus::InternalError,
     tokens::kRejected},
    {HttpStatus::NotFound, HttpStatus::NotFound, HttpStatus::InternalError,
     tokens::kNotFound},
    {HttpStatus::InternalError, HttpStatus::InternalError,
     HttpStatus::InternalError, tokens::kStoreFailed},
    {HttpStatus::Conflict, HttpStatus::Conflict, HttpStatus::Conflict,
     tokens::kBusy},
    {HttpStatus::ServiceUnavailable, HttpStatus::ServiceUnavailable,
     HttpStatus::ServiceUnavailable, tokens::kNotAvailable},
    {HttpStatus::Conflict, HttpStatus::Conflict, HttpStatus::InternalError,
     tokens::kTuneFailed},
});

static_assert(kFailureRows.size() ==
                  static_cast<std::size_t>(PortFailure::TuneFailed) + 1,
              "every port failure needs its row");

/// The status of one row for the family of the port.
// uses-cert: stamp GOLD 0500-545C-4981-CE4F
HttpStatus statusOf(const FailureRow &row, PortDomain domain)
{
    if (domain == PortDomain::Tuner) {
        return row.tuner;
    }
    if (domain == PortDomain::TunerStatus) {
        return row.tunerStatus;
    }
    return row.audio;
}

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

// uses-cert: stamp GOLD E470-A0C3-9DC6-F83B
std::string_view requestErrorToken(BodyRule rule, ApiError error)
{
    if (error == ApiError::InvalidName) {
        return tokens::kInvalidName;
    }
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

// uses-cert: stamp GOLD C197-FFF9-8151-14AA
boot::HttpResponse portFailureResponse(PortDomain domain, PortFailure failure)
{
    const FailureRow &row = kFailureRows[static_cast<std::size_t>(failure)];
    const HttpStatus status = statusOf(row, domain);
    if (domain == PortDomain::Alarms || domain == PortDomain::Spectrum) {
        return boot::HttpResponse{status, legacyErrorAnswer(row.reason)};
    }
    return errorResponse(status, row.reason);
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
