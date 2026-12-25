// uses-cert: stamp-file GOLD 4117-D40B-F87A-6B3F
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
// uses-cert: stamp GOLD 235E-B8B7-B442-FB9E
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
    {HttpStatus::Conflict, kErrorRecoveryInstalling,
     kMessageRecoveryInstalling},
});

/// The status and texts of one failure.
// uses-cert: stamp GOLD 6588-EE7F-5F5F-1A1B
const FailureText& textOf(EndpointFailure failure)
{
    return kFailureTexts[static_cast<std::size_t>(failure)];
}

}  // namespace

// uses-cert: stamp GOLD C6FA-5CFF-466B-C934
HttpResponse failureResponse(EndpointFailure failure)
{
    const FailureText& text = textOf(failure);
    JsonObjectBuilder json;
    json.addText(kJsonErrorField, text.code);
    json.addText(kJsonMessageField, text.message);
    return HttpResponse{text.status, json.str()};
}

// uses-cert: stamp GOLD DD2F-3B2A-5262-95B2
HttpResponse restartingResponse()
{
    JsonObjectBuilder json;
    json.addText(kJsonStatusField, kJsonStatusRestarting);
    return HttpResponse{HttpStatus::Ok, json.str()};
}

// uses-cert: stamp GOLD 1A9D-FA23-82F3-5BC0
HttpResponse otaStoredResponse(core::Delay<core::s> after)
{
    JsonObjectBuilder json;
    json.addText(kJsonStatusField, kJsonStatusStored);
    json.addNumber(kJsonRebootSecField,
                   static_cast<std::uint64_t>(after.value()));
    return HttpResponse{HttpStatus::Ok, json.str()};
}

// uses-cert: stamp GOLD 3E49-D97F-F96F-63FD
HttpResponse otaFailureResponse(EndpointFailure failure)
{
    const FailureText& text = textOf(failure);
    JsonObjectBuilder json;
    json.addText(kJsonErrorField, text.code);
    return HttpResponse{text.status, json.str()};
}

// uses-cert: stamp GOLD F0DC-83F3-7E84-B198
HttpResponse notServedResponse()
{
    return HttpResponse{HttpStatus::NotFound, {}};
}

}  // namespace boot
