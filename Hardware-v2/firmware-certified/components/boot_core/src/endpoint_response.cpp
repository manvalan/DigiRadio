// uses-cert: stamp-file GOLD B5AC-99C5-0E0F-9861
/// @file
/// Status, error codes and texts of the boot endpoint answers.

#include "boot/endpoint_response.hpp"

#include <array>
#include <cstddef>
#include <string_view>

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"

namespace boot {

namespace {

/// Status, error code and text of one failure.
// uses-cert: stamp GOLD FE54-D151-CB18-888F
struct FailureText {
    HttpStatus status;
    std::string_view code;
    std::string_view message;
};

/// Texts of the failures, in the order of EndpointFailure.
constexpr auto kFailureTexts = std::to_array<FailureText>({
    {HttpStatus::BadRequest, kErrorSizeMissing, kMessageSizeMissing},
    {HttpStatus::PayloadTooLarge, kErrorSizeTooLarge, kMessageSizeTooLarge},
    {HttpStatus::Conflict, kErrorRebootIntoSafe, kMessageRebootIntoSafe},
    {HttpStatus::Conflict, kErrorNoSafeImage, kMessageNoSafeImage},
    {HttpStatus::Conflict, kErrorTargetChanged, kMessageTargetChanged},
    {HttpStatus::InternalError, kErrorSlotTableFailed,
     kMessageSlotTableFailed},
    {HttpStatus::InternalError, kErrorSlotTableInvalid,
     kMessageSlotTableInvalid},
    {HttpStatus::InternalError, kErrorWriteFailed, kMessageWriteFailed},
    {HttpStatus::InternalError, kErrorActivationFailed,
     kMessageActivationFailed},
    {HttpStatus::BadRequest, kErrorBodyIncomplete, kMessageBodyIncomplete},
    {HttpStatus::BadRequest, kErrorBodyOverrun, kMessageBodyOverrun},
    {HttpStatus::Conflict, kErrorRestartPending, kMessageRestartPending},
    {HttpStatus::InternalError, kErrorConsentNotStored,
     kMessageConsentNotStored},
    {HttpStatus::Conflict, kErrorConsentNotReady, kMessageConsentNotReady},
    {HttpStatus::Conflict, kErrorAlreadyConfirmed, kMessageAlreadyConfirmed},
    {HttpStatus::BadRequest, kErrorBadConsent, kMessageBadConsent},
});

}  // namespace

// uses-cert: stamp GOLD 9A26-316B-DB28-0084
HttpResponse failureResponse(EndpointFailure failure)
{
    const FailureText& text =
        kFailureTexts[static_cast<std::size_t>(failure)];
    JsonObjectBuilder json;
    json.addText(kJsonErrorField, text.code);
    json.addText(kJsonMessageField, text.message);
    return HttpResponse{text.status, json.str()};
}

// uses-cert: stamp GOLD 4763-FA9D-7C6F-00E5
HttpResponse restartingResponse()
{
    JsonObjectBuilder json;
    json.addText(kJsonStatusField, kJsonStatusRestarting);
    return HttpResponse{HttpStatus::Ok, json.str()};
}

// uses-cert: stamp GOLD 857B-F98B-DA8A-7802
HttpResponse notServedResponse()
{
    return HttpResponse{HttpStatus::NotFound, {}};
}

}  // namespace boot
