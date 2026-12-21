// uses-cert: stamp-file GOLD 7181-7768-4BF1-14DC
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

// uses-cert: stamp GOLD 5EA3-3455-A3EB-327B
PlatformStatus AnalogGate::bootSafe()
{
    const PlatformStatus off = rails_.forceOff();
    // Refuse the pins before the first one floats.
    record_.withdrawPins();
    const PlatformStatus released = releaseAll(analogPins_);
    return off.has_value() ? released : off;
}

// uses-cert: stamp GOLD E975-BBA3-CD76-7B3D
PlatformStatus AnalogGate::shutDown()
{
    record_.withdrawPins();
    const PlatformStatus released = releaseAll(analogPins_);
    const PlatformStatus off = rails_.disableAnalog();
    return released.has_value() ? off : released;
}

// uses-cert: stamp GOLD B2CF-840B-9DFF-BAA1
bool AnalogGate::analogEnabled() const noexcept
{
    return rails_.analogEnabled();
}

// uses-cert: stamp GOLD 5A1A-BC43-3961-8DEE
bool AnalogGate::mayUseAnalogPins(std::uint32_t nowMs) const noexcept
{
    return !record_.pinsWithdrawn() && rails_.settled(nowMs);
}

// uses-cert: stamp GOLD BE11-7DE4-BB25-88F6
PlatformStatus AnalogGate::enableAnalog(
    const ExplicitCommand& command, std::uint32_t nowMs)
{
    if (record_.otaLocked()) {
        return std::unexpected(PlatformError::OtaInProgress);
    }
    const PowerChange change = rails_.analogEnabled()
        ? PowerChange::Unchanged
        : PowerChange::PoweredOn;
    const PlatformStatus enabled = rails_.enableAnalog(command, nowMs);
    if (enabled.has_value()) {
        record_.notePoweredOn(change);
    }
    return enabled;
}

// uses-cert: stamp GOLD 025E-C6C4-275F-7337
std::uint32_t AnalogGate::powerCycles() const noexcept
{
    return record_.powerCycles();
}

// uses-cert: stamp GOLD DF00-4840-229E-223C
void AnalogGate::lockForOta() noexcept
{
    record_.lockForOta(rails_);
}

// uses-cert: stamp GOLD 22AB-D312-8625-E0AF
void AnalogGate::unlockAfterOta() noexcept
{
    record_.unlockAfterOta();
}

// uses-cert: stamp GOLD B847-2055-FF32-49B2
bool AnalogGate::analogOffByOta() const noexcept
{
    return !rails_.analogEnabled() && record_.heldOffByOta();
}

// uses-cert: stamp GOLD 854A-E408-0F72-7706
bool AnalogGate::otaLocked() const noexcept
{
    return record_.otaLocked();
}

}  // namespace platform
