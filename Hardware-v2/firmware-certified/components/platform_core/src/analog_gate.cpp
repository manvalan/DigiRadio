// uses-cert: stamp-file GOLD 2717-915E-7F89-508C
/// @file
/// Ordering of the analog power switch and the pins wired to the domain.
#include "platform/analog_gate.hpp"

namespace platform {

// uses-cert: stamp GOLD 07AB-F80B-3C79-2CE5
PlatformStatus AnalogGate::bootSafe()
{
    const std::lock_guard held{writer_};
    const PlatformStatus off = rails_.forceOff();
    // Refuse the pins before the first one floats.
    record_.withdrawPins();
    const PlatformStatus released = analogPins_.release();
    return off.has_value() ? released : off;
}

// uses-cert: stamp GOLD 6803-017C-5945-FF30
PlatformStatus AnalogGate::shutDown()
{
    const std::lock_guard held{writer_};
    record_.withdrawPins();
    const PlatformStatus released = analogPins_.release();
    const PlatformStatus off = rails_.forceOff();
    return released.has_value() ? off : released;
}

// uses-cert: stamp GOLD 6593-E329-DA54-D5E3
bool AnalogGate::analogEnabled() const noexcept
{
    return rails_.analogEnabled();
}

// uses-cert: stamp GOLD 249D-1875-AE4B-A533
bool AnalogGate::mayUseAnalogPins(
    core::Instant<core::ms> now) const noexcept
{
    return !record_.pinsWithdrawn() && rails_.settled(now);
}

// uses-cert: stamp GOLD 8633-3D8E-A008-1C8A
PlatformResult<PowerChange> AnalogGate::enableAnalog(
    const ExplicitCommand& command, core::Instant<core::ms> now)
{
    const std::lock_guard held{writer_};
    if (record_.otaLocked()) {
        return std::unexpected(PlatformError::OtaInProgress);
    }
    if (restart_.pending() == boot::RestartPending::Yes) {
        return std::unexpected(PlatformError::RestartPending);
    }
    const PlatformResult<PowerChange> raised = raise(command, now);
    if (raised.has_value()) {
        record_.notePoweredOn(*raised);
    }
    return raised;
}

// uses-cert: stamp GOLD 9A80-31F7-BDF4-2ADA
PlatformResult<PowerChange> AnalogGate::raise(
    const ExplicitCommand& command, core::Instant<core::ms> now)
{
    const PowerChange change = rails_.analogEnabled()
        ? PowerChange::Unchanged
        : PowerChange::PoweredOn;
    if (change == PowerChange::PoweredOn) {
        const PlatformStatus floated = analogPins_.release();
        if (!floated.has_value()) {
            return std::unexpected(floated.error());
        }
    }
    return rails_.enableAnalog(command, now).transform(
        [change] { return change; });
}

// uses-cert: stamp GOLD BB3E-53F7-0063-1AA5
core::PowerEpoch AnalogGate::powerEpoch() const noexcept
{
    return record_.powerEpoch();
}

// uses-cert: stamp GOLD D6E5-6833-CAA4-83D6
void AnalogGate::lockForOta() noexcept
{
    const std::lock_guard held{writer_};
    record_.lockForOta(rails_);
}

// uses-cert: stamp GOLD 610E-FA80-538D-3FC5
void AnalogGate::unlockAfterOta() noexcept
{
    const std::lock_guard held{writer_};
    record_.unlockAfterOta();
}

// uses-cert: stamp GOLD B471-8374-A33A-028D
bool AnalogGate::analogOffByOta() const noexcept
{
    return !rails_.analogEnabled() && record_.heldOffByOta();
}

// uses-cert: stamp GOLD 8AF4-9A39-34C7-561D
bool AnalogGate::otaLocked() const noexcept
{
    return record_.otaLocked();
}

}  // namespace platform
