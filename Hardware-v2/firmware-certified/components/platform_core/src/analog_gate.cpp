// uses-cert: stamp-file GOLD B77E-7E4F-DFA5-B3B3
/// @file
/// Ordering of the analog power switch and the pins wired to the domain.
#include "platform/analog_gate.hpp"

namespace platform {

// uses-cert: stamp GOLD B822-F7B7-76B1-0E26
PlatformStatus AnalogGate::bootSafe()
{
    const PlatformStatus off = rails_.forceOff();
    const PlatformStatus released = releaseAnalogPins();
    return off.has_value() ? released : off;
}

// uses-cert: stamp GOLD 88A6-AFA5-3264-A91D
PlatformStatus AnalogGate::shutDown()
{
    const PlatformStatus released = releaseAnalogPins();
    const PlatformStatus off = rails_.disableAnalog();
    return released.has_value() ? off : released;
}

// uses-cert: stamp GOLD E3EB-8414-6E8F-6983
PlatformStatus AnalogGate::releaseAnalogPins()
{
    PlatformStatus first{};
    bool missing = false;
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

// uses-cert: stamp GOLD 2C95-804D-2370-8E11
bool AnalogGate::analogEnabled() const noexcept
{
    return rails_.analogEnabled();
}

// uses-cert: stamp GOLD C30C-EC3B-AC74-E0E9
bool AnalogGate::mayUseAnalogPins(std::uint32_t nowMs) const noexcept
{
    return rails_.settled(nowMs);
}

// uses-cert: stamp GOLD DDE0-84F2-7D8B-5AEC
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

// uses-cert: stamp GOLD 1425-8148-1928-45A7
void AnalogGate::notePoweredOn(std::uint32_t newCycles) noexcept
{
    cutByOta_ = false;
    powerCycles_ += newCycles;
}

// uses-cert: stamp GOLD 0079-466C-320A-2ACF
std::uint32_t AnalogGate::powerCycles() const noexcept
{
    return powerCycles_;
}

// uses-cert: stamp GOLD D862-849B-264A-89F3
void AnalogGate::lockForOta() noexcept
{
    otaLocked_ = true;
    cutByOta_ = cutByOta_ || rails_.analogEnabled();
}

// uses-cert: stamp GOLD 1F88-DDF0-B3E4-5AD6
void AnalogGate::unlockAfterOta() noexcept
{
    otaLocked_ = false;
}

// uses-cert: stamp GOLD 812B-23B4-CE26-989C
bool AnalogGate::analogOffByOta() const noexcept
{
    return !rails_.analogEnabled() && (otaLocked_ || cutByOta_);
}

}  // namespace platform
