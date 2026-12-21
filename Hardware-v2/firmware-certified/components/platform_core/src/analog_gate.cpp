// uses-cert: stamp-file GOLD 136B-DA5E-2B00-8573
/// @file
/// Ordering of the analog power switch and the pins wired to the domain.
#include "platform/analog_gate.hpp"

namespace platform {

// uses-cert: stamp GOLD 3D82-29F3-6DC8-76C2
PlatformStatus AnalogGate::bootSafe()
{
    const std::lock_guard held{writer_};
    const PlatformStatus off = rails_.forceOff();
    // Refuse the pins before the first one floats.
    record_.withdrawPins();
    const PlatformStatus released = analogPins_.release();
    return off.has_value() ? released : off;
}

// uses-cert: stamp GOLD 956F-9266-C0C6-2E6F
PlatformStatus AnalogGate::shutDown()
{
    const std::lock_guard held{writer_};
    record_.withdrawPins();
    const PlatformStatus released = analogPins_.release();
    const PlatformStatus off = rails_.forceOff();
    return released.has_value() ? off : released;
}

// uses-cert: stamp GOLD 9E46-2944-30B5-63B3
bool AnalogGate::analogEnabled() const noexcept
{
    return rails_.analogEnabled();
}

// uses-cert: stamp GOLD E091-39C5-F42A-6B02
bool AnalogGate::mayUseAnalogPins(std::uint32_t nowMs) const noexcept
{
    return !record_.pinsWithdrawn() && rails_.settled(nowMs);
}

// uses-cert: stamp GOLD F393-EB2B-2280-D6C7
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

// uses-cert: stamp GOLD 0BD4-F1E7-AD56-2EE0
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

// uses-cert: stamp GOLD DB7A-1D93-B963-2BFB
std::uint32_t AnalogGate::powerCycles() const noexcept
{
    return record_.powerCycles();
}

// uses-cert: stamp GOLD 320C-4BFC-F643-F9C7
void AnalogGate::lockForOta() noexcept
{
    const std::lock_guard held{writer_};
    record_.lockForOta(rails_);
}

// uses-cert: stamp GOLD F7AB-57A1-B9E0-AEBB
void AnalogGate::unlockAfterOta() noexcept
{
    const std::lock_guard held{writer_};
    record_.unlockAfterOta();
}

// uses-cert: stamp GOLD ADF5-7FA8-8360-CF4F
bool AnalogGate::analogOffByOta() const noexcept
{
    return !rails_.analogEnabled() && record_.heldOffByOta();
}

// uses-cert: stamp GOLD AE30-D5FF-4263-3270
bool AnalogGate::otaLocked() const noexcept
{
    return record_.otaLocked();
}

}  // namespace platform
