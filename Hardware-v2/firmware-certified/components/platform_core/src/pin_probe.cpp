// uses-cert: stamp-file GOLD 274E-2018-21B3-16CC
/// @file
/// The pin probe: one held pin, released when its time is up.
#include "platform/pin_probe.hpp"

#include <tuple>

namespace platform {

// uses-cert: stamp GOLD C608-77F3-FE81-5BD9
PlatformStatus PinProbe::start(
    const ProbeRequest& request, core::Instant<core::ms> now)
{
    if (busy()) {
        return std::unexpected(PlatformError::Busy);
    }
    IGpioPin* const pin = isProbeGpio(request.gpio())
        ? pins_.pin(request.gpio())
        : nullptr;
    if (pin == nullptr) {
        return std::unexpected(PlatformError::BadArgument);
    }
    if (!mayDrive(request.gpio(), now)) {
        return std::unexpected(PlatformError::NotPowered);
    }
    const PlatformStatus driven = pin->setOutput(request.level());
    if (driven) {
        held_.emplace(*pin, request.gpio(), now,
                      core::convertTo<core::ms>(request.duration().value()));
    } else {
        floatPin(*pin);
    }
    return driven;
}

// uses-cert: stamp GOLD BB3E-5DA9-01BC-9CC5
PlatformStatus PinProbe::tick(core::Instant<core::ms> now)
{
    if (!busy() || mayStayHeld(now)) {
        return {};
    }
    const PlatformStatus released = held_->pin.releaseToHighZ();
    if (released) {
        held_.reset();
    }
    return released;
}

// uses-cert: stamp GOLD 58C7-2388-9997-B524
bool PinProbe::mayDrive(
    core::GpioNumber gpio, core::Instant<core::ms> now) const noexcept
{
    return !isAnalogDomainPin(gpio) || analog_.mayUseAnalogPins(now);
}

// uses-cert: stamp GOLD CFDE-0370-AEC3-6F31
bool PinProbe::mayStayHeld(core::Instant<core::ms> now) const noexcept
{
    return now - held_->started < held_->hold
        && mayDrive(held_->gpio, now);
}

// uses-cert: stamp GOLD AAF6-5386-D1E7-A3B1
void PinProbe::floatPin(IGpioPin& pin)
{
    std::ignore = pin.releaseToHighZ();
}

}  // namespace platform
