// uses-cert: stamp-file GOLD 4B7C-D7DF-11D8-5F8F
/// @file
/// Ordering of the analog power switch and the pins wired to the domain.
#include "platform/analog_gate.hpp"

namespace platform {

// uses-cert: stamp GOLD 8BA2-D04F-F79C-7EA6
PlatformStatus AnalogGate::bootSafe()
{
    const std::lock_guard held{writer_};
    const PlatformStatus off = rails_.forceOff();
    // Refuse the pins before the first one floats.
    record_.withdrawPins();
    const PlatformStatus released = analogPins_.release();
    return off.has_value() ? released : off;
}

// uses-cert: stamp GOLD 3C16-52F5-5740-DB3A
PlatformStatus AnalogGate::shutDown()
{
    const std::lock_guard held{writer_};
    record_.withdrawPins();
    const PlatformStatus released = analogPins_.release();
    const PlatformStatus off = rails_.forceOff();
    return released.has_value() ? off : released;
}

// uses-cert: stamp GOLD 3CA8-8AA4-16AD-14DD
bool AnalogGate::analogEnabled() const noexcept
{
    return rails_.analogEnabled();
}

// uses-cert: stamp GOLD 147D-49FB-6AE0-9B5D
bool AnalogGate::mayUseAnalogPins(
    core::Instant<core::ms> now) const noexcept
{
    return !record_.pinsWithdrawn() && rails_.settled(now);
}

// uses-cert: stamp GOLD 1512-15F6-496B-BFEC
PlatformResult<PowerChange> AnalogGate::enableAnalog(
    const ExplicitCommand& command, core::Instant<core::ms> now)
{
    const std::lock_guard held{writer_};
    if (record_.otaLocked()) {
        return std::unexpected(PlatformError::OtaInProgress);
    }
    const PlatformResult<PowerChange> raised = raise(command, now);
    if (raised.has_value()) {
        record_.notePoweredOn(*raised);
    }
    return raised;
}

// uses-cert: stamp GOLD 01A2-D039-63DB-EFB8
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

// uses-cert: stamp GOLD 0500-D345-3D25-D0A5
core::PowerEpoch AnalogGate::powerEpoch() const noexcept
{
    return record_.powerEpoch();
}

// uses-cert: stamp GOLD 891A-5BB4-FDA2-F946
void AnalogGate::lockForOta() noexcept
{
    const std::lock_guard held{writer_};
    record_.lockForOta(rails_);
}

// uses-cert: stamp GOLD 9034-6473-A64D-AB94
void AnalogGate::unlockAfterOta() noexcept
{
    const std::lock_guard held{writer_};
    record_.unlockAfterOta();
}

// uses-cert: stamp GOLD D936-1B9A-66CA-6076
bool AnalogGate::analogOffByOta() const noexcept
{
    return !rails_.analogEnabled() && record_.heldOffByOta();
}

// uses-cert: stamp GOLD 4C10-996D-A3CC-7042
bool AnalogGate::otaLocked() const noexcept
{
    return record_.otaLocked();
}

}  // namespace platform
