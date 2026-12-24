// uses-cert: stamp-file GOLD 3AF4-FB85-6F62-02AE
/// @file
/// Recovery endpoint: boot the idle safe image or refuse with a reason.

#include "boot/recovery_endpoint.hpp"

#include "boot/endpoint_response.hpp"
#include "boot/safe_slot.hpp"

namespace boot {

// uses-cert: stamp GOLD B670-EC02-2D6B-0194
RecoveryEndpoint::RecoveryEndpoint(
    ISlotTable& slots, IBootControl& control,
    const InstallStatusCell& install, SafeSlotArbiter& arbiter) noexcept
    : slots_(slots), control_(control), install_(install), arbiter_(arbiter)
{
}

// uses-cert: stamp GOLD 5648-904C-E05D-C813
HttpResponse RecoveryEndpoint::handle(const HttpRequest& request)
{
    if (request.method != HttpMethod::Post) {
        return notServedResponse();
    }
    if (control_.restartState() != RestartState::Idle) {
        return failureResponse(EndpointFailure::RestartPending);
    }
    if (install_.get().isRewritingSlot()) {
        return failureResponse(EndpointFailure::RecoveryInstalling);
    }
    return bootSafeImage();
}

// uses-cert: stamp GOLD CCF6-138B-2E5E-DFBF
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
