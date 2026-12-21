// uses-cert: stamp-file GOLD 78A4-2326-D758-A2F5
/// @file
/// Ordering of the analog power switch and the pins wired to the domain.
#include "platform/analog_gate.hpp"

namespace platform {

// uses-cert: stamp GOLD E69C-A30D-33F0-C578
PlatformStatus AnalogGate::bootSafe()
{
    const PlatformStatus off = rails_.forceOff();
    const PlatformStatus released = releaseAnalogPins();
    return off.has_value() ? released : off;
}

// uses-cert: stamp GOLD 50A8-14C3-5922-5BEB
PlatformStatus AnalogGate::shutDown()
{
    const PlatformStatus released = releaseAnalogPins();
    const PlatformStatus off = rails_.disableAnalog();
    return released.has_value() ? off : released;
}

// uses-cert: stamp GOLD CB38-BC37-A004-1986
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

// uses-cert: stamp GOLD 44B8-C7F1-B6B5-C3E8
bool AnalogGate::analogEnabled() const noexcept
{
    return rails_.analogEnabled();
}

// uses-cert: stamp GOLD 8EC6-569D-4BFD-A1B2
bool AnalogGate::mayUseAnalogPins(std::uint32_t nowMs) const noexcept
{
    return rails_.settled(nowMs);
}

// uses-cert: stamp GOLD 2FB8-B66E-D20A-1A48
PlatformStatus AnalogGate::enableAnalog(
    const ExplicitCommand& command, std::uint32_t nowMs)
{
    if (otaLocked_) {
        return std::unexpected(PlatformError::OtaInProgress);
    }
    const PlatformStatus enabled = rails_.enableAnalog(command, nowMs);
    if (enabled.has_value()) {
        cutByOta_ = false;
    }
    return enabled;
}

// uses-cert: stamp GOLD 8A50-A880-6ECE-C5B0
void AnalogGate::lockForOta() noexcept
{
    otaLocked_ = true;
    cutByOta_ = cutByOta_ || rails_.analogEnabled();
}

// uses-cert: stamp GOLD C13A-B059-CE34-DF67
void AnalogGate::unlockAfterOta() noexcept
{
    otaLocked_ = false;
}

// uses-cert: stamp GOLD 85DB-DBC2-7C8B-4704
bool AnalogGate::analogOffByOta() const noexcept
{
    return !rails_.analogEnabled() && (otaLocked_ || cutByOta_);
}

}  // namespace platform
