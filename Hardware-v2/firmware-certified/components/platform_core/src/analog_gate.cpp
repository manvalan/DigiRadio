// uses-cert: stamp-file GOLD 67E1-AABE-BF57-0CC8
/// @file
/// Ordering of the analog power switch and the pins wired to the domain.
#include "platform/analog_gate.hpp"

namespace platform {

// uses-cert: stamp GOLD 14AB-6FB9-10E3-631A
PlatformStatus AnalogGate::bootSafe()
{
    const std::lock_guard held{writer_};
    const PlatformStatus off = rails_.forceOff();
    // Refuse the pins before the first one floats.
    record_.withdrawPins();
    const PlatformStatus released = analogPins_.release();
    return off.has_value() ? released : off;
}

// uses-cert: stamp GOLD 9C56-0D96-CF2B-9BD4
PlatformStatus AnalogGate::shutDown()
{
    const std::lock_guard held{writer_};
    record_.withdrawPins();
    const PlatformStatus released = analogPins_.release();
    const PlatformStatus off = rails_.forceOff();
    return released.has_value() ? off : released;
}

// uses-cert: stamp GOLD FDE4-B1F4-7851-F774
bool AnalogGate::analogEnabled() const noexcept
{
    return rails_.analogEnabled();
}

// uses-cert: stamp GOLD C41B-229C-602D-ECFD
bool AnalogGate::mayUseAnalogPins(std::uint32_t nowMs) const noexcept
{
    return !record_.pinsWithdrawn() && rails_.settled(nowMs);
}

// uses-cert: stamp GOLD 37B1-282B-4185-CBA2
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

// uses-cert: stamp GOLD 0F3E-C7F4-40E0-4BE6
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

// uses-cert: stamp GOLD 1116-C4E6-A53B-90D1
core::PowerEpoch AnalogGate::powerCycles() const noexcept
{
    return record_.powerCycles();
}

// uses-cert: stamp GOLD 780C-16AF-60B0-13A1
void AnalogGate::lockForOta() noexcept
{
    const std::lock_guard held{writer_};
    record_.lockForOta(rails_);
}

// uses-cert: stamp GOLD 8590-2C35-9EA8-34CA
void AnalogGate::unlockAfterOta() noexcept
{
    const std::lock_guard held{writer_};
    record_.unlockAfterOta();
}

// uses-cert: stamp GOLD 5250-13A6-FB64-E2A9
bool AnalogGate::analogOffByOta() const noexcept
{
    return !rails_.analogEnabled() && record_.heldOffByOta();
}

// uses-cert: stamp GOLD 4E35-56DF-88EC-83D6
bool AnalogGate::otaLocked() const noexcept
{
    return record_.otaLocked();
}

}  // namespace platform
