// uses-cert: stamp-file GOLD 5CE0-3E6C-3D89-CB5E
/// @file
/// One table for the failures of every command of the platform.

#include "api/platform_answers.hpp"

#include <algorithm>
#include <array>
#include <string_view>

#include "api/json_keys.hpp"
#include "api/status_answers.hpp"

namespace api {

namespace {

using boot::HttpStatus;
using platform::PlatformError;

/// Status and reason of one failed command.
// uses-cert: stamp GOLD 3FED-90C0-2322-F2FA
struct PlatformFailureRow {
    PlatformError error;
    HttpStatus status;
    std::string_view reason;
};

/// The errors with their own answer.
constexpr auto kPlatformFailureRows = std::to_array<PlatformFailureRow>({
    {PlatformError::Denied, HttpStatus::Forbidden, tokens::kForbidden},
    {PlatformError::OtaInProgress, HttpStatus::Conflict,
     tokens::kOtaInProgress},
    {PlatformError::NotPowered, HttpStatus::Conflict,
     tokens::kChargeNotSafe},
    {PlatformError::BatteryCritical, HttpStatus::Conflict,
     tokens::kBatteryCritical},
    {PlatformError::RestartPending, HttpStatus::Conflict,
     tokens::kRestartPending},
});

/// The answer of every other error.
constexpr PlatformFailureRow kOtherFailure{
    PlatformError::Driver, HttpStatus::InternalError, tokens::kPinError};

}  // namespace

// uses-cert: stamp GOLD 8805-5977-FDC6-DB51
boot::HttpResponse platformFailureResponse(PlatformError error)
{
    const auto found = std::ranges::find(kPlatformFailureRows, error,
                                         &PlatformFailureRow::error);
    const PlatformFailureRow& row =
        found == kPlatformFailureRows.end() ? kOtherFailure : *found;
    return boot::HttpResponse{row.status, errorAnswer(row.reason)};
}

}  // namespace api
