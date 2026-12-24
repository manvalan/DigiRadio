// uses-cert: stamp-file GOLD 22CB-7153-83EC-7678
/// @file
/// Recovery endpoint: boot the idle safe image or refuse with a reason.

#include "boot/recovery_endpoint.hpp"

#include "boot/endpoint_response.hpp"
#include "boot/safe_slot.hpp"

namespace boot {

// uses-cert: stamp GOLD 36E1-9BA6-53DF-2745
RecoveryEndpoint::RecoveryEndpoint(ISlotTable& slots, IBootControl& control,
                                   const IUpdatePower& power) noexcept
    : slots_(slots), control_(control), power_(power)
{
}

// uses-cert: stamp GOLD 9765-2737-EE32-2056
HttpResponse RecoveryEndpoint::handle(const HttpRequest& request)
{
    if (request.method != HttpMethod::Post) {
        return notServedResponse();
    }
    if (control_.restartState() != RestartState::Idle) {
        return failureResponse(EndpointFailure::RestartPending);
    }
    if (power_.now() == UpdatePower::TooLow) {
        return failureResponse(EndpointFailure::BatteryLow);
    }
    return bootSafeImage();
}

// uses-cert: stamp GOLD 3302-AD72-49CE-E88B
HttpResponse RecoveryEndpoint::bootSafeImage()
{
    const auto safe = findRestorableSafeSlot(slots_);
    if (!safe) {
        return failureResponse(EndpointFailure::SlotTableFailed);
    }
    if (!safe->has_value()) {
        return failureResponse(EndpointFailure::NoSafeImage);
    }
    const auto booted = bootIntoSlot(control_, safe->value());
    if (!booted) {
        return failureResponse(EndpointFailure::ActivationFailed);
    }
    return restartingResponse();
}

}  // namespace boot
