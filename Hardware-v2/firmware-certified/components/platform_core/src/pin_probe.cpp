// uses-cert: stamp-file GOLD F3F0-F024-C4F8-96FD
/// @file
/// The pin probe: one held pin, released when its time is up.
#include "platform/pin_probe.hpp"

#include <tuple>

namespace platform {

// uses-cert: stamp GOLD ECF3-DA1B-A7DD-55AF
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
        hold(*pin, request.gpio(), {nowMs, request.durationMs()});
    } else {
        floatPin(*pin);
    }
    return driven;
}

// uses-cert: stamp GOLD D79B-E188-C63B-E8A1
PlatformStatus PinProbe::tick(std::uint32_t nowMs)
{
    if (!busy() || mayStayHeld(nowMs)) {
        return {};
    }
    const PlatformStatus released = held_->releaseToHighZ();
    if (released) {
        held_ = nullptr;
    }
    return released;
}

// uses-cert: stamp GOLD 8B7F-0195-1CA2-152A
bool PinProbe::mayDrive(
    std::uint8_t gpio, std::uint32_t nowMs) const noexcept
{
    return !isAnalogDomainPin(gpio) || analog_.mayUseAnalogPins(nowMs);
}

// uses-cert: stamp GOLD 7999-A5F2-9A8C-1DA9
bool PinProbe::mayStayHeld(std::uint32_t nowMs) const noexcept
{
    // Unsigned subtraction gives the elapsed time across a clock wrap.
    return nowMs - window_.startedMs < window_.durationMs
        && mayDrive(heldGpio_, nowMs);
}

// uses-cert: stamp GOLD CCAA-3D6C-17B8-8F0F
void PinProbe::floatPin(IGpioPin& pin)
{
    std::ignore = pin.releaseToHighZ();
}

// uses-cert: stamp GOLD 0388-F150-F64C-7E2F
void PinProbe::hold(
    IGpioPin& pin, std::uint8_t gpio, const Window& window) noexcept
{
    held_ = &pin;
    heldGpio_ = gpio;
    window_ = window;
}

}  // namespace platform
