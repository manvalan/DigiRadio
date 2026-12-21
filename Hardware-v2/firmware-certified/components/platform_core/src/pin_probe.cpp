// uses-cert: stamp-file GOLD 33F6-8F38-92DB-84C9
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

}  // namespace

// uses-cert: stamp GOLD 86AC-DF94-34DA-6BC4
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
        held_.emplace(*pin, request.gpio(), nowMs,
                      core::convertTo<core::ms>(request.duration().value()));
    } else {
        floatPin(*pin);
    }
    return driven;
}

// uses-cert: stamp GOLD 7A44-077C-A45B-49EB
PlatformStatus PinProbe::tick(std::uint32_t nowMs)
{
    if (!busy() || mayStayHeld(nowMs)) {
        return {};
    }
    const PlatformStatus released = held_->pin.releaseToHighZ();
    if (released) {
        held_.reset();
    }
    return released;
}

// uses-cert: stamp GOLD 6E5F-C88B-1898-52A0
bool PinProbe::mayDrive(
    core::GpioNumber gpio, std::uint32_t nowMs) const noexcept
{
    return !isAnalogDomainPin(gpio) || analog_.mayUseAnalogPins(nowMs);
}

// uses-cert: stamp GOLD 1F85-F6CF-6A8A-61D0
bool PinProbe::mayStayHeld(std::uint32_t nowMs) const noexcept
{
    // Unsigned subtraction gives the elapsed time across a clock wrap.
    return nowMs - held_->startedMs < held_->hold.value()
        && mayDrive(held_->gpio, nowMs);
}

// uses-cert: stamp GOLD BBC1-4B62-7853-0E16
void PinProbe::floatPin(IGpioPin& pin)
{
    std::ignore = pin.releaseToHighZ();
}

}  // namespace platform
