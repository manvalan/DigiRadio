// uses-cert: stamp-file GOLD 07BA-FFD1-1112-BE52
/// @file
/// Recovery endpoint: boot the idle safe image or refuse with a reason.

#include "boot/recovery_endpoint.hpp"

#include "boot/endpoint_response.hpp"
#include "boot/safe_slot.hpp"

namespace boot {

// uses-cert: stamp GOLD 1AEE-1CDA-7764-35F5
RecoveryEndpoint::RecoveryEndpoint(ISlotTable& slots, IBootControl& control,
                                   ISafeSwitchNote& note) noexcept
    : slots_(slots), control_(control), note_(note)
{
}

// uses-cert: stamp GOLD 5A65-7864-BE66-DC00
HttpResponse RecoveryEndpoint::handle(const HttpRequest& request)
{
    if (request.method != HttpMethod::Post) {
        return notServedResponse();
    }
    if (control_.restartState() != RestartState::Idle) {
        return failureResponse(EndpointFailure::RestartPending);
    }
    return bootSafeImage();
}

// uses-cert: stamp GOLD 28C6-83D5-2B74-C030
HttpResponse RecoveryEndpoint::bootSafeImage()
{
    const auto safe = findRestorableSafeSlot(slots_);
    if (!safe) {
        return failureResponse(EndpointFailure::SlotTableFailed);
    }
    if (!safe->has_value()) {
        return failureResponse(EndpointFailure::NoSafeImage);
    }
    const auto booted = bootIntoSafeSlot(
        control_, note_, {safe->value(), SafeSwitchReason::Requested});
    if (!booted) {
        return failureResponse(EndpointFailure::ActivationFailed);
    }
    return restartingResponse();
}

}  // namespace boot
