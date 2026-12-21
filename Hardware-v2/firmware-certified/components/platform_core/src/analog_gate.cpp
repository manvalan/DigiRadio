// uses-cert: stamp-file GOLD AF4C-C465-A3F9-093E
/// @file
/// Ordering of the analog power switch and the pins wired to the domain.
#include "platform/analog_gate.hpp"

namespace platform {

// uses-cert: stamp GOLD E1AB-56EF-2543-2344
PlatformStatus AnalogGate::bootSafe()
{
    const PlatformStatus off = rails_.forceOff();
    const PlatformStatus released = releaseAnalogPins();
    return off.has_value() ? released : off;
}

// uses-cert: stamp GOLD 30A6-493D-A458-9BD0
PlatformStatus AnalogGate::shutDown()
{
    const PlatformStatus released = releaseAnalogPins();
    const PlatformStatus off = rails_.disableAnalog();
    return released.has_value() ? off : released;
}

// uses-cert: stamp GOLD 79C4-FE93-CD76-8ADB
PlatformStatus AnalogGate::releaseAnalogPins()
{
    PlatformStatus first{};
    bool missing = false;
    pinsWithdrawn_ = true;
    for (IGpioPin* const pin : analogPins_) {
        if (pin == nullptr) {
            missing = true;
            continue;
        }
        const PlatformStatus released = pin->releaseToHighZ();
        if (first.has_value()) {
            first = released;
        }
    }
    if (missing) {
        return std::unexpected(PlatformError::BadArgument);
    }
    return first;
}

// uses-cert: stamp GOLD 275B-B9AE-B61C-BE94
bool AnalogGate::analogEnabled() const noexcept
{
    return rails_.analogEnabled();
}

// uses-cert: stamp GOLD FBDB-5028-A1BC-12B2
bool AnalogGate::mayUseAnalogPins(std::uint32_t nowMs) const noexcept
{
    return !pinsWithdrawn_ && rails_.settled(nowMs);
}

// uses-cert: stamp GOLD CE42-9372-7DA0-E51F
PlatformStatus AnalogGate::enableAnalog(
    const ExplicitCommand& command, std::uint32_t nowMs)
{
    if (otaLocked_) {
        return std::unexpected(PlatformError::OtaInProgress);
    }
    const bool wasOn = rails_.analogEnabled();
    const PlatformStatus enabled = rails_.enableAnalog(command, nowMs);
    if (enabled.has_value()) {
        notePoweredOn(wasOn ? 0U : 1U);
    }
    return enabled;
}

// uses-cert: stamp GOLD 5815-D11C-07E1-8F60
void AnalogGate::notePoweredOn(std::uint32_t newCycles) noexcept
{
    cutByOta_ = false;
    powerCycles_ += newCycles;
    pinsWithdrawn_ = false;
}

// uses-cert: stamp GOLD 6214-81CE-D5C3-1154
std::uint32_t AnalogGate::powerCycles() const noexcept
{
    return powerCycles_;
}

// uses-cert: stamp GOLD 7B46-4CB6-3A40-8E1D
void AnalogGate::lockForOta() noexcept
{
    otaLocked_ = true;
    cutByOta_ = cutByOta_ || rails_.analogEnabled();
}

// uses-cert: stamp GOLD F114-2AE4-F4E6-2228
void AnalogGate::unlockAfterOta() noexcept
{
    otaLocked_ = false;
}

// uses-cert: stamp GOLD DD6A-1343-E332-CE22
bool AnalogGate::analogOffByOta() const noexcept
{
    return !rails_.analogEnabled() && (otaLocked_ || cutByOta_);
}

}  // namespace platform
