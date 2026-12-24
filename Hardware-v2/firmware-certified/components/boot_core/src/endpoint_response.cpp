// uses-cert: stamp-file GOLD B0CF-4218-1010-C154
/// @file
/// Status, error codes and texts of the boot endpoint answers.

#include "boot/endpoint_response.hpp"

#include <array>
#include <cstddef>
#include <string_view>

#include "boot/json_constants.hpp"
#include "boot/json_writer.hpp"
#include "core/quantity.hpp"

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
    {HttpStatus::Conflict, kErrorBatteryLow, kMessageBatteryLow},
});

/// The status and texts of one failure.
// uses-cert: stamp GOLD 4A34-3604-84D3-9A90
const FailureText& textOf(EndpointFailure failure)
{
    return kFailureTexts[static_cast<std::size_t>(failure)];
}

}  // namespace

// uses-cert: stamp GOLD 2874-93E1-E4A7-49B0
HttpResponse failureResponse(EndpointFailure failure)
{
    const FailureText& text = textOf(failure);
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

// uses-cert: stamp GOLD C9B2-2C0C-E8C8-B995
HttpResponse otaStoredResponse(core::Delay<core::s> after)
{
    JsonObjectBuilder json;
    json.addText(kJsonStatusField, kJsonStatusStored);
    json.addNumber(kJsonRebootSecField,
                   static_cast<std::uint64_t>(after.value()));
    return HttpResponse{HttpStatus::Ok, json.str()};
}

// uses-cert: stamp GOLD 16C5-DDAB-7A56-1BFB
HttpResponse otaFailureResponse(EndpointFailure failure)
{
    const FailureText& text = textOf(failure);
    JsonObjectBuilder json;
    json.addText(kJsonErrorField, text.code);
    return HttpResponse{text.status, json.str()};
}

// uses-cert: stamp GOLD 857B-F98B-DA8A-7802
HttpResponse notServedResponse()
{
    return HttpResponse{HttpStatus::NotFound, {}};
}

}  // namespace boot
