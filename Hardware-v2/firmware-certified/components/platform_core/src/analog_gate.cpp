// uses-cert: stamp-file GOLD 2D3D-69A6-10BB-B32B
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

// uses-cert: stamp GOLD 9652-EC2A-A2F7-DFC6
PlatformStatus AnalogGate::bootSafe()
{
    const std::lock_guard held{writer_};
    const PlatformStatus off = rails_.forceOff();
    // Refuse the pins before the first one floats.
    record_.withdrawPins();
    const PlatformStatus released = releaseAll(analogPins_);
    return off.has_value() ? released : off;
}

// uses-cert: stamp GOLD DCFB-53F8-A4E2-8D51
PlatformStatus AnalogGate::shutDown()
{
    const std::lock_guard held{writer_};
    record_.withdrawPins();
    const PlatformStatus released = releaseAll(analogPins_);
    const PlatformStatus off = rails_.disableAnalog();
    return released.has_value() ? off : released;
}

// uses-cert: stamp GOLD 25B5-68E9-DC9B-2DC9
bool AnalogGate::analogEnabled() const noexcept
{
    return rails_.analogEnabled();
}

// uses-cert: stamp GOLD 16E5-7C88-A4B5-4466
bool AnalogGate::mayUseAnalogPins(std::uint32_t nowMs) const noexcept
{
    return !record_.pinsWithdrawn() && rails_.settled(nowMs);
}

// uses-cert: stamp GOLD 6843-2981-32E7-49F4
PlatformResult<PowerChange> AnalogGate::enableAnalog(
    const ExplicitCommand& command, std::uint32_t nowMs)
{
    const std::lock_guard held{writer_};
    if (record_.otaLocked()) {
        return std::unexpected(PlatformError::OtaInProgress);
    }
    const PlatformResult<PowerChange> raised = raise(command, nowMs);
    if (raised.has_value()) {
        record_.notePoweredOn(*raised);
    }
    return raised;
}

// uses-cert: stamp GOLD 7C39-26F8-E2B3-4225
PlatformResult<PowerChange> AnalogGate::raise(
    const ExplicitCommand& command, std::uint32_t nowMs)
{
    const PowerChange change = rails_.analogEnabled()
        ? PowerChange::Unchanged
        : PowerChange::PoweredOn;
    if (change == PowerChange::PoweredOn) {
        const PlatformStatus floated = releaseAll(analogPins_);
        if (!floated.has_value()) {
            return std::unexpected(floated.error());
        }
    }
    return rails_.enableAnalog(command, nowMs).transform(
        [change] { return change; });
}

// uses-cert: stamp GOLD 6C36-84E1-41E6-5DF5
std::uint32_t AnalogGate::powerCycles() const noexcept
{
    return record_.powerCycles();
}

// uses-cert: stamp GOLD A490-9FB1-742A-6EF7
void AnalogGate::lockForOta() noexcept
{
    const std::lock_guard held{writer_};
    record_.lockForOta(rails_);
}

// uses-cert: stamp GOLD E740-BF3A-025C-B5FD
void AnalogGate::unlockAfterOta() noexcept
{
    const std::lock_guard held{writer_};
    record_.unlockAfterOta();
}

// uses-cert: stamp GOLD B7C0-30C1-4E64-4D68
bool AnalogGate::analogOffByOta() const noexcept
{
    return !rails_.analogEnabled() && record_.heldOffByOta();
}

// uses-cert: stamp GOLD 1F17-F403-BF35-1535
bool AnalogGate::otaLocked() const noexcept
{
    return record_.otaLocked();
}

}  // namespace platform
