// uses-cert: stamp-file GOLD 3E77-B3D0-75B2-4304
/// @file
/// The pin probe: one held pin, released when its time is up.
#include "platform/pin_probe.hpp"

#include <tuple>

namespace platform {

// uses-cert: stamp GOLD 2D9F-34C6-DFDA-8004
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

// uses-cert: stamp GOLD 14CD-14B5-427B-041F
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

// uses-cert: stamp GOLD D839-8753-1674-2320
bool PinProbe::mayDrive(
    core::GpioNumber gpio, core::Instant<core::ms> now) const noexcept
{
    return !isAnalogDomainPin(gpio) || analog_.mayUseAnalogPins(now);
}

// uses-cert: stamp GOLD 1BA4-4B02-0403-5CB7
bool PinProbe::mayStayHeld(core::Instant<core::ms> now) const noexcept
{
    return now - held_->started < held_->hold
        && mayDrive(held_->gpio, now);
}

// uses-cert: stamp GOLD 704F-7DF9-7AAF-076D
void PinProbe::floatPin(IGpioPin& pin)
{
    std::ignore = pin.releaseToHighZ();
}

}  // namespace platform
