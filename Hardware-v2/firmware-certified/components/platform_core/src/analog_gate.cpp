// uses-cert: stamp-file GOLD 2D04-E058-EE41-DB6B
/// @file
/// Ordering of the analog power switch and the pins wired to the domain.
#include "platform/analog_gate.hpp"

namespace platform {

// uses-cert: stamp GOLD CAD5-18B2-F07D-A758
PlatformStatus AnalogGate::bootSafe()
{
    const PlatformStatus off = rails_.forceOff();
    const PlatformStatus released = releaseAnalogPins();
    return off.has_value() ? released : off;
}

// uses-cert: stamp GOLD 18BD-6871-7C66-D94D
PlatformStatus AnalogGate::shutDown()
{
    const PlatformStatus released = releaseAnalogPins();
    const PlatformStatus off = rails_.disableAnalog();
    return released.has_value() ? off : released;
}

// uses-cert: stamp GOLD 7002-9F60-B394-B687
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

// uses-cert: stamp GOLD AB24-F27E-F531-3D7D
bool AnalogGate::mayUseAnalogPins(std::uint32_t nowMs) const noexcept
{
    return rails_.settled(nowMs);
}

// uses-cert: stamp GOLD B223-0B8B-62F0-633C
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

// uses-cert: stamp GOLD 0E07-E126-3D24-4EAE
void AnalogGate::lockForOta() noexcept
{
    otaLocked_ = true;
    cutByOta_ = cutByOta_ || rails_.analogEnabled();
}

// uses-cert: stamp GOLD D329-5276-9985-4888
void AnalogGate::unlockAfterOta() noexcept
{
    otaLocked_ = false;
}

// uses-cert: stamp GOLD 816C-D172-B13B-DB7B
bool AnalogGate::analogOffByOta() const noexcept
{
    return !rails_.analogEnabled() && (otaLocked_ || cutByOta_);
}

}  // namespace platform
