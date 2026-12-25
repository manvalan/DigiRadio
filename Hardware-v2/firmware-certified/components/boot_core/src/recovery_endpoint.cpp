// uses-cert: stamp-file GOLD 9861-35DD-E890-4326
/// @file
/// Recovery endpoint: boot the idle safe image or refuse with a reason.

#include "boot/recovery_endpoint.hpp"

#include "boot/endpoint_response.hpp"
#include "boot/safe_slot.hpp"

namespace boot {

// uses-cert: stamp GOLD 001C-1757-4950-2723
RecoveryEndpoint::RecoveryEndpoint(ISlotTable& slots, IBootControl& control,
                                   const InstallStatusCell& install,
                                   SafeSlotWay way) noexcept
    : slots_(slots), control_(control), install_(install), way_(way)
{
}

// uses-cert: stamp GOLD 3E89-2F94-3C4E-C085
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

/// The slot is taken before it is looked at, so the installer cannot erase
/// what is being chosen; it stays taken once the restart is asked.
// uses-cert: stamp GOLD D585-DCAB-4B37-0DFD
HttpResponse RecoveryEndpoint::bootSafeImage()
{
    if (!way_.arbiter.claim(SafeSlotUse::Boot)) {
        return failureResponse(EndpointFailure::RecoveryInstalling);
    }
    const auto chosen = chooseSafeImage();
    if (!chosen) {
        way_.arbiter.release(SafeSlotUse::Boot);
        return failureResponse(chosen.error());
    }
    return restartingResponse();
}

// uses-cert: stamp GOLD 80FE-76C5-1B08-AFE5
std::expected<void, EndpointFailure> RecoveryEndpoint::chooseSafeImage()
{
    const auto safe = findRestorableSafeSlot(slots_);
    if (!safe) {
        return std::unexpected(EndpointFailure::SlotTableFailed);
    }
    if (!safe->has_value()) {
        return std::unexpected(EndpointFailure::NoSafeImage);
    }
    const auto booted = bootIntoSafeSlot(
        control_, way_.note, {safe->value(), SafeSwitchReason::Requested});
    if (!booted) {
        return std::unexpected(EndpointFailure::ActivationFailed);
    }
    return {};
}

}  // namespace boot
