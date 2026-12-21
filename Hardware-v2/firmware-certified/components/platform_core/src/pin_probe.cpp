// uses-cert: stamp-file GOLD 944F-8DF6-EB05-2E20
/// @file
/// The pin probe: one held pin, released when its time is up.
#include "platform/pin_probe.hpp"

#include <tuple>

namespace platform {

// uses-cert: stamp GOLD 25E2-AAAD-3D79-DC64
PlatformStatus PinProbe::start(
    const ProbeRequest& request, std::uint32_t nowMs)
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
    if (!mayDrive(request.gpio(), nowMs)) {
        return std::unexpected(PlatformError::NotPowered);
    }
    const PlatformStatus driven = pin->setOutput(request.level());
    if (driven) {
        hold(*pin, {nowMs, request.durationMs()});
    } else {
        floatPin(*pin);
    }
    return driven;
}

// uses-cert: stamp GOLD 8A2C-7881-6749-E588
PlatformStatus PinProbe::tick(std::uint32_t nowMs)
{
    // Unsigned subtraction gives the elapsed time across a clock wrap.
    if (!busy() || nowMs - window_.startedMs < window_.durationMs) {
        return {};
    }
    const PlatformStatus released = held_->releaseToHighZ();
    if (released) {
        held_ = nullptr;
    }
    return released;
}

// uses-cert: stamp GOLD 9E4E-9987-041A-B571
bool PinProbe::mayDrive(
    std::uint8_t gpio, std::uint32_t nowMs) const noexcept
{
    return !isAnalogDomainPin(gpio) || analog_.mayUseAnalogPins(nowMs);
}

// uses-cert: stamp GOLD 153C-A676-9BFD-026A
void PinProbe::floatPin(IGpioPin& pin)
{
    std::ignore = pin.releaseToHighZ();
}

// uses-cert: stamp GOLD 288E-845D-37F8-7DDA
void PinProbe::hold(IGpioPin& pin, const Window& window) noexcept
{
    held_ = &pin;
    window_ = window;
}

}  // namespace platform
