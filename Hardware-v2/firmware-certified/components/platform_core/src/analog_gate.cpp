// uses-cert: stamp-file GOLD BA20-F25B-EE0C-E70B
/// @file
/// Ordering of the analog power switch and the pins wired to the domain.
#include "platform/analog_gate.hpp"

namespace platform {

namespace {

/// Floats every analog pin there is, going on past failures. Returns
/// BadArgument when an entry is null, else the first error.
// uses-cert: stamp GOLD 81AE-19E2-693C-46B4
PlatformStatus releaseAll(AnalogGate::AnalogPins pins)
{
    PlatformStatus first{};
    bool missing = false;
    for (IGpioPin* const pin : pins) {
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

}  // namespace

// uses-cert: stamp GOLD 927F-B1DB-D345-1DE0
PlatformStatus AnalogGate::bootSafe()
{
    const PlatformStatus off = rails_.forceOff();
    // Refuse the pins before the first one floats.
    pinsWithdrawn_ = true;
    const PlatformStatus released = releaseAll(analogPins_);
    return off.has_value() ? released : off;
}

// uses-cert: stamp GOLD 58A7-DA38-FABE-42A3
PlatformStatus AnalogGate::shutDown()
{
    pinsWithdrawn_ = true;
    const PlatformStatus released = releaseAll(analogPins_);
    const PlatformStatus off = rails_.disableAnalog();
    return released.has_value() ? off : released;
}

// uses-cert: stamp GOLD 12DF-3E51-E4EE-DAD4
bool AnalogGate::analogEnabled() const noexcept
{
    return rails_.analogEnabled();
}

// uses-cert: stamp GOLD B9ED-2C9E-D216-D1FA
bool AnalogGate::mayUseAnalogPins(std::uint32_t nowMs) const noexcept
{
    return !pinsWithdrawn_ && rails_.settled(nowMs);
}

// uses-cert: stamp GOLD 764B-9783-5C83-17FC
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

// uses-cert: stamp GOLD 7AD1-DF54-2ECC-1912
std::uint32_t AnalogGate::powerCycles() const noexcept
{
    return powerCycles_;
}

// uses-cert: stamp GOLD 2ADF-2436-50EA-DA69
void AnalogGate::lockForOta() noexcept
{
    otaLocked_ = true;
    cutByOta_ = cutByOta_ || rails_.analogEnabled();
}

// uses-cert: stamp GOLD 059B-7277-7DED-49B2
void AnalogGate::unlockAfterOta() noexcept
{
    otaLocked_ = false;
}

// uses-cert: stamp GOLD 08CD-7794-0BC5-AE81
bool AnalogGate::analogOffByOta() const noexcept
{
    return !rails_.analogEnabled() && (otaLocked_ || cutByOta_);
}

// uses-cert: stamp GOLD E059-E921-9AEE-53F4
void AnalogGate::notePoweredOn(std::uint32_t newCycles) noexcept
{
    cutByOta_ = false;
    powerCycles_ += newCycles;
    pinsWithdrawn_ = false;
}

// uses-cert: stamp GOLD 64F5-C9E7-FE95-A01B
bool AnalogGate::otaLocked() const noexcept
{
    return otaLocked_;
}

}  // namespace platform
