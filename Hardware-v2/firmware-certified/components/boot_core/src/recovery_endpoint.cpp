// uses-cert: stamp-file GOLD FAC2-1D23-AE74-CE5F
/// @file
/// Recovery endpoint: boot the idle safe image or refuse with a reason.

#include "boot/recovery_endpoint.hpp"

#include "boot/endpoint_response.hpp"
#include "boot/safe_slot.hpp"

namespace boot {

// uses-cert: stamp GOLD 2A4E-A9D3-8105-7A3C
RecoveryEndpoint::RecoveryEndpoint(
    ISlotTable& slots, IBootControl& control,
    const InstallStatusCell& install, SafeSlotArbiter& arbiter) noexcept
    : slots_(slots), control_(control), install_(install), arbiter_(arbiter)
{
}

// uses-cert: stamp GOLD 4D4E-B08E-D917-1E03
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
// uses-cert: stamp GOLD 90AE-AD6F-0605-CB63
HttpResponse RecoveryEndpoint::bootSafeImage()
{
    if (!arbiter_.claim(SafeSlotUse::Boot)) {
        return failureResponse(EndpointFailure::RecoveryInstalling);
    }
    const auto chosen = chooseSafeImage();
    if (!chosen) {
        arbiter_.release(SafeSlotUse::Boot);
        return failureResponse(chosen.error());
    }
    return restartingResponse();
}

// uses-cert: stamp GOLD 1DE1-1037-63CF-3B9C
std::expected<void, EndpointFailure> RecoveryEndpoint::chooseSafeImage()
{
    const auto safe = findRestorableSafeSlot(slots_);
    if (!safe) {
        return std::unexpected(EndpointFailure::SlotTableFailed);
    }
    if (!safe->has_value()) {
        return std::unexpected(EndpointFailure::NoSafeImage);
    }
    if (!bootIntoSlot(control_, safe->value())) {
        return std::unexpected(EndpointFailure::ActivationFailed);
    }
    return {};
}

}  // namespace boot
