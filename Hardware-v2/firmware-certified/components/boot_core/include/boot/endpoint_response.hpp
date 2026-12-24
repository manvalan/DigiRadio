// uses-cert: stamp-file GOLD 7146-110E-02D1-34BD
/// @file
/// Answers of the boot endpoints: one error per failure, and the restart.
#pragma once

#include "boot/http_types.hpp"
#include "core/quantity.hpp"

namespace boot {

/// Reasons why an endpoint refuses or fails a request. Each one has one
/// HTTP status, one error code and one text, given by failureResponse().
enum class EndpointFailure {
    SizeMissing,
    SizeTooLarge,
    RebootIntoSafeFirst,
    NoSafeImage,
    TargetChanged,
    SlotTableFailed,
    InvalidTable,
    WriteFailed,
    ActivationFailed,
    BodyIncomplete,
    BodyOverrun,
    RestartPending,
    ConsentNotStored,
    ConsentNotReady,
    AlreadyConfirmed,
    ConsentBodyUnknown,
    BatteryLow,
    RecoveryInstalling
};

/// Answer with the status, the error code and the text of the failure, as
/// one JSON object.
[[nodiscard]] HttpResponse failureResponse(EndpointFailure failure);

/// Answer of an accepted image or recovery: the board restarts after it.
[[nodiscard]] HttpResponse restartingResponse();

/// The legacy answer of an image written by the upload:
/// {"status":"stored","reboot_sec":seconds}.
[[nodiscard]] HttpResponse otaStoredResponse(core::Delay<core::s> after);

/// The legacy answer of a failed upload: the status of the failure and
/// {"error":code}.
[[nodiscard]] HttpResponse otaFailureResponse(EndpointFailure failure);

/// Answer to a method that the endpoint does not serve.
[[nodiscard]] HttpResponse notServedResponse();

}  // namespace boot
