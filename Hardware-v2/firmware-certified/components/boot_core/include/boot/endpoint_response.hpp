// uses-cert: stamp-file GOLD 19A0-E361-09C4-A27F
/// @file
/// Answers of the boot endpoints: one error per failure, and the restart.
#pragma once

#include "boot/http_types.hpp"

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
    ConsentBodyUnknown
};

/// Answer with the status, the error code and the text of the failure, as
/// one JSON object.
[[nodiscard]] HttpResponse failureResponse(EndpointFailure failure);

/// Answer of an accepted image or recovery: the board restarts after it.
[[nodiscard]] HttpResponse restartingResponse();

/// Answer to a method that the endpoint does not serve.
[[nodiscard]] HttpResponse notServedResponse();

}  // namespace boot
