// uses-cert: stamp-file GOLD A72B-059C-4FCB-363D
/// @file
/// Ordering of the analog power switch and the pins wired to the domain.
#include "platform/analog_gate.hpp"

namespace platform {

// uses-cert: stamp GOLD 947D-3107-4A76-E7CB
PlatformStatus AnalogGate::bootSafe()
{
    const std::lock_guard held{writer_};
    const PlatformStatus off = rails_.forceOff();
    // Refuse the pins before the first one floats.
    record_.withdrawPins();
    const PlatformStatus released = analogPins_.release();
    return off.has_value() ? released : off;
}

// uses-cert: stamp GOLD FB07-D95D-D265-1B9E
PlatformStatus AnalogGate::shutDown()
{
    const std::lock_guard held{writer_};
    record_.withdrawPins();
    const PlatformStatus released = analogPins_.release();
    const PlatformStatus off = rails_.forceOff();
    return released.has_value() ? off : released;
}

// uses-cert: stamp GOLD 8B5F-FA97-74A5-CD45
bool AnalogGate::analogEnabled() const noexcept
{
    return rails_.analogEnabled();
}

// uses-cert: stamp GOLD B063-13F2-D6A3-9558
bool AnalogGate::mayUseAnalogPins(std::uint32_t nowMs) const noexcept
{
    return !record_.pinsWithdrawn() && rails_.settled(nowMs);
}

// uses-cert: stamp GOLD 71A6-C0FC-3F58-3D7C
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

// uses-cert: stamp GOLD C4B9-086B-BF85-219B
PlatformResult<PowerChange> AnalogGate::raise(
    const ExplicitCommand& command, std::uint32_t nowMs)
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
    return rails_.enableAnalog(command, nowMs).transform(
        [change] { return change; });
}

// uses-cert: stamp GOLD CBD0-51F7-8C86-343A
core::PowerEpoch AnalogGate::powerEpoch() const noexcept
{
    return record_.powerEpoch();
}

// uses-cert: stamp GOLD 28AF-46AC-D212-3D8E
void AnalogGate::lockForOta() noexcept
{
    const std::lock_guard held{writer_};
    record_.lockForOta(rails_);
}

// uses-cert: stamp GOLD A227-12A0-DF35-F4EF
void AnalogGate::unlockAfterOta() noexcept
{
    const std::lock_guard held{writer_};
    record_.unlockAfterOta();
}

// uses-cert: stamp GOLD FA10-14AF-C956-A773
bool AnalogGate::analogOffByOta() const noexcept
{
    return !rails_.analogEnabled() && record_.heldOffByOta();
}

// uses-cert: stamp GOLD 9D48-7015-9E85-2A8C
bool AnalogGate::otaLocked() const noexcept
{
    return record_.otaLocked();
}

}  // namespace platform
