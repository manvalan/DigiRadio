// uses-cert: stamp-file GOLD C5E7-8935-5002-053A
/// @file
/// The HTTP answers the application endpoints share.

#include "api/endpoint_answers.hpp"

#include <array>
#include <cstddef>
#include <utility>

#include "api/json_keys.hpp"
#include "api/mixer_keys.hpp"
#include "api/status_answers.hpp"
#include "boot/endpoint_response.hpp"

namespace api {

namespace {

/// Statuses and reason of one port failure.
// uses-cert: stamp GOLD C960-C1B3-07B9-D250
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
    {HttpStatus::Conflict, HttpStatus::Conflict, HttpStatus::Conflict,
     tokens::kBatteryLow},
    {HttpStatus::ServiceUnavailable, HttpStatus::ServiceUnavailable,
     HttpStatus::ServiceUnavailable, tokens::kWarming},
    {HttpStatus::Conflict, HttpStatus::Conflict, HttpStatus::Conflict,
     tokens::kStopping},
    {HttpStatus::Conflict, HttpStatus::Conflict, HttpStatus::Conflict,
     tokens::kSleepFade},
    {HttpStatus::Conflict, HttpStatus::Conflict, HttpStatus::Conflict,
     tokens::kDspDownload},
    {HttpStatus::Conflict, HttpStatus::Conflict, HttpStatus::Conflict,
     tokens::kOtaHold},
    {HttpStatus::Conflict, HttpStatus::Conflict, HttpStatus::Conflict,
     tokens::kRestartPendingHold},
    {HttpStatus::Conflict, HttpStatus::Conflict, HttpStatus::Conflict,
     tokens::kStandby},
});

static_assert(kFailureRows.size() ==
                  static_cast<std::size_t>(PortFailure::HeldStandby) + 1,
              "every port failure needs its row");

/// The status of one row for the family of the port.
// uses-cert: stamp GOLD BDDB-0607-471D-3751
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
// uses-cert: stamp GOLD 7FC7-2C9C-D77D-3172
boot::HttpResponse errorResponse(HttpStatus status, std::string_view reason)
{
    return boot::HttpResponse{status, errorAnswer(reason)};
}

}  // namespace

// uses-cert: stamp GOLD D8C7-4584-4CE3-A5D5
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

// uses-cert: stamp GOLD 817D-C13F-BBF0-4565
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

// uses-cert: stamp GOLD 32B2-B9A6-FE28-7229
boot::HttpResponse requestErrorResponse(BodyRule rule, ApiError error)
{
    return errorResponse(HttpStatus::BadRequest,
                         requestErrorToken(rule, error));
}

// uses-cert: stamp GOLD BE64-53A5-A19D-A930
std::optional<std::string_view> heldReasonOf(PortFailure failure)
{
    if (failure < PortFailure::HeldStopping) {
        return std::nullopt;
    }
    return kFailureRows[static_cast<std::size_t>(failure)].reason;
}

// uses-cert: stamp GOLD A2CB-9980-6E85-8DB5
boot::HttpResponse heldMixerResponse(
    PortFailure held, const JsonBuilder& mixer)
{
    JsonBuilder body = soundHeldBody(heldReasonOf(held).value_or(""));
    body.addObject(keys::kMixer, mixer);
    return {boot::HttpStatus::Conflict, body.str()};
}

// uses-cert: stamp GOLD C7E9-63F8-C1F3-DA5A
boot::HttpResponse portFailureResponse(PortDomain domain, PortFailure failure)
{
    const FailureRow &row = kFailureRows[static_cast<std::size_t>(failure)];
    const HttpStatus status = statusOf(row, domain);
    if (failure >= PortFailure::HeldStopping) {
        return boot::HttpResponse{status, soundHeldAnswer(row.reason)};
    }
    if (domain == PortDomain::Alarms || domain == PortDomain::Spectrum) {
        return boot::HttpResponse{status, legacyErrorAnswer(row.reason)};
    }
    return errorResponse(status, row.reason);
}

// uses-cert: stamp GOLD 7FA1-F9C4-E831-9F0C
boot::HttpResponse forbiddenResponse()
{
    return errorResponse(HttpStatus::Forbidden, tokens::kForbidden);
}

// uses-cert: stamp GOLD 176D-99C5-E6EB-A647
boot::HttpResponse okResponse(std::string body)
{
    return boot::HttpResponse{HttpStatus::Ok, std::move(body)};
}

}  // namespace api
