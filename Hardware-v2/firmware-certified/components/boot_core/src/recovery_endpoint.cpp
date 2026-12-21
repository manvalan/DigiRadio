// uses-cert: stamp-file GOLD 2E05-B50D-AC1B-0D7A
/// @file
/// Recovery endpoint: boot the idle safe image or refuse with a reason.

#include "boot/recovery_endpoint.hpp"

#include "boot/endpoint_response.hpp"
#include "boot/safe_slot.hpp"

namespace boot {

// uses-cert: stamp GOLD 5B08-1ED4-BA40-5B99
RecoveryEndpoint::RecoveryEndpoint(ISlotTable& slots,
                                   IBootControl& control) noexcept
    : slots_(slots), control_(control)
{
}

// uses-cert: stamp GOLD 73B5-1692-DE32-74E4
HttpResponse RecoveryEndpoint::handle(const HttpRequest& request)
{
    if (request.method != HttpMethod::Post) {
        return notServedResponse();
    }
    return bootSafeImage();
}

// uses-cert: stamp GOLD 5B67-06D4-A223-36D4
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
