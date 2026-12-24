// uses-cert: stamp-file GOLD EB09-4879-58C2-367A
/// @file
/// Recovery endpoint: boot the idle safe image or refuse with a reason.

#include "boot/recovery_endpoint.hpp"

#include "boot/endpoint_response.hpp"
#include "boot/safe_slot.hpp"

namespace boot {

// uses-cert: stamp GOLD C1F9-C776-7154-F531
RecoveryEndpoint::RecoveryEndpoint(
    ISlotTable& slots, IBootControl& control,
    const InstallStatusCell& install) noexcept
    : slots_(slots), control_(control), install_(install)
{
}

// uses-cert: stamp GOLD A0E1-CF7D-40B1-60A9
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

// uses-cert: stamp GOLD F73A-95D3-6633-E4A0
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
