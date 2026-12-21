// uses-cert: stamp-file GOLD 3394-5DDC-CC5D-2D82
/// @file
/// The pin probe: one held pin, released when its time is up.
#include "platform/pin_probe.hpp"

#include <tuple>

namespace platform {

namespace {

/// The level as the pin port takes it.
// uses-cert: stamp GOLD 6CD3-A1E3-ADA4-331F
std::uint8_t wireLevel(core::PinLevel level) noexcept
{
    return level == core::PinLevel::High ? kProbeLevelHigh : kProbeLevelLow;
}

/// The time of a probe on the clock the probe reads.
// uses-cert: stamp GOLD D8ED-DC0B-44BF-5896
std::uint32_t holdMs(ProbeDuration duration) noexcept
{
    return static_cast<std::uint32_t>(
        core::convertTo<core::ms>(duration.value()).value());
}

}  // namespace

// uses-cert: stamp GOLD 5D90-2265-8F45-1E27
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
    const PlatformStatus driven = pin->setOutput(wireLevel(request.level()));
    if (driven) {
        hold(*pin, request.gpio(), {nowMs, holdMs(request.duration())});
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
