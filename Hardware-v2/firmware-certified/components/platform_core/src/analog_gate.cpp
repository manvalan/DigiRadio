// uses-cert: stamp-file GOLD 6E74-0BC1-CC81-A5D8
/// @file
/// Ordering of the analog power switch and the pins wired to the domain.
#include "platform/analog_gate.hpp"

namespace platform {

// uses-cert: stamp GOLD CCAC-0E58-B9D7-0690
PlatformStatus AnalogGate::bootSafe()
{
    const std::lock_guard held{writer_};
    const PlatformStatus off = rails_.forceOff();
    // Refuse the pins before the first one floats.
    record_.withdrawPins();
    const PlatformStatus released = analogPins_.release();
    return off.has_value() ? released : off;
}

// uses-cert: stamp GOLD 5065-2EB8-04F1-BC83
PlatformStatus AnalogGate::shutDown()
{
    const std::lock_guard held{writer_};
    record_.withdrawPins();
    const PlatformStatus released = analogPins_.release();
    const PlatformStatus off = rails_.forceOff();
    return released.has_value() ? off : released;
}

// uses-cert: stamp GOLD B3A5-2883-91FA-BF0D
bool AnalogGate::analogEnabled() const noexcept
{
    return rails_.analogEnabled();
}

// uses-cert: stamp GOLD CEEB-B191-F509-A0BB
bool AnalogGate::mayUseAnalogPins(
    core::Instant<core::ms> now) const noexcept
{
    return !record_.pinsWithdrawn() && rails_.settled(now);
}

// uses-cert: stamp GOLD C312-3364-618D-4B46
PlatformResult<PowerChange> AnalogGate::enableAnalog(
    const ExplicitCommand& command, core::Instant<core::ms> now)
{
    const std::lock_guard held{writer_};
    if (record_.otaLocked()) {
        return std::unexpected(PlatformError::OtaInProgress);
    }
    if (restart_.pending() == core::RestartPending::Yes) {
        return std::unexpected(PlatformError::RestartPending);
    }
    const PlatformResult<PowerChange> raised = raise(command, now);
    if (raised.has_value()) {
        record_.notePoweredOn(*raised);
    }
    return raised;
}

// uses-cert: stamp GOLD 1160-EA14-46B2-C246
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

// uses-cert: stamp GOLD 5E73-4BEF-F4B7-B7DA
core::PowerEpoch AnalogGate::powerEpoch() const noexcept
{
    return record_.powerEpoch();
}

// uses-cert: stamp GOLD 5E01-7502-25B9-DB5F
void AnalogGate::lockForOta() noexcept
{
    const std::lock_guard held{writer_};
    record_.lockForOta(rails_);
}

// uses-cert: stamp GOLD 9033-F4E0-7601-5B34
void AnalogGate::unlockAfterOta() noexcept
{
    const std::lock_guard held{writer_};
    record_.unlockAfterOta();
}

// uses-cert: stamp GOLD AB03-7929-8E3B-52C6
bool AnalogGate::analogOffByOta() const noexcept
{
    return !rails_.analogEnabled() && record_.heldOffByOta();
}

// uses-cert: stamp GOLD 6886-339B-95C6-30F9
bool AnalogGate::otaLocked() const noexcept
{
    return record_.otaLocked();
}

}  // namespace platform
