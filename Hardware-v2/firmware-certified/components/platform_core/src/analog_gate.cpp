// uses-cert: stamp-file GOLD 4DC0-CC25-8579-1F8F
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

// uses-cert: stamp GOLD B1DF-AD7D-EE7E-E47D
PlatformStatus AnalogGate::bootSafe()
{
    const PlatformStatus off = rails_.forceOff();
    // Refuse the pins before the first one floats.
    record_.withdrawPins();
    const PlatformStatus released = releaseAll(analogPins_);
    return off.has_value() ? released : off;
}

// uses-cert: stamp GOLD B024-4DAF-13EE-3657
PlatformStatus AnalogGate::shutDown()
{
    record_.withdrawPins();
    const PlatformStatus released = releaseAll(analogPins_);
    const PlatformStatus off = rails_.disableAnalog();
    return released.has_value() ? off : released;
}

// uses-cert: stamp GOLD 80A2-0CB0-268D-DEAD
bool AnalogGate::analogEnabled() const noexcept
{
    return rails_.analogEnabled();
}

// uses-cert: stamp GOLD BF17-2E24-F9C8-7D7A
bool AnalogGate::mayUseAnalogPins(std::uint32_t nowMs) const noexcept
{
    return !record_.pinsWithdrawn() && rails_.settled(nowMs);
}

// uses-cert: stamp GOLD B7EC-3276-6F15-F2F9
PlatformStatus AnalogGate::enableAnalog(
    const ExplicitCommand& command, std::uint32_t nowMs)
{
    if (record_.otaLocked()) {
        return std::unexpected(PlatformError::OtaInProgress);
    }
    const PowerChange change = rails_.analogEnabled()
        ? PowerChange::Unchanged
        : PowerChange::PoweredOn;
    const PlatformStatus enabled = raise(command, nowMs);
    if (enabled.has_value()) {
        record_.notePoweredOn(change);
    }
    return enabled;
}

// uses-cert: stamp GOLD 5AA3-0314-0595-89CE
PlatformStatus AnalogGate::raise(
    const ExplicitCommand& command, std::uint32_t nowMs)
{
    if (!rails_.analogEnabled()) {
        const PlatformStatus floated = releaseAll(analogPins_);
        if (!floated.has_value()) {
            return floated;
        }
    }
    return rails_.enableAnalog(command, nowMs);
}

// uses-cert: stamp GOLD 68A5-DB2C-5F96-8F2D
std::uint32_t AnalogGate::powerCycles() const noexcept
{
    return record_.powerCycles();
}

// uses-cert: stamp GOLD BF16-6E12-D589-D7DC
void AnalogGate::lockForOta() noexcept
{
    record_.lockForOta(rails_);
}

// uses-cert: stamp GOLD ADA0-0CE5-F054-3CB5
void AnalogGate::unlockAfterOta() noexcept
{
    record_.unlockAfterOta();
}

// uses-cert: stamp GOLD 24AC-B120-BEC4-8BC0
bool AnalogGate::analogOffByOta() const noexcept
{
    return !rails_.analogEnabled() && record_.heldOffByOta();
}

// uses-cert: stamp GOLD 9EC7-A4A0-E822-1600
bool AnalogGate::otaLocked() const noexcept
{
    return record_.otaLocked();
}

}  // namespace platform
