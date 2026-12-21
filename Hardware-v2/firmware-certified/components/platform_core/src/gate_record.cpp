// uses-cert: stamp-file GOLD E660-475A-13FC-C710
/// @file
/// Bookkeeping of the analog gate.
#include "platform/gate_record.hpp"

namespace platform {

// uses-cert: stamp GOLD 775B-C330-FEDB-97F6
void GateRecord::withdrawPins() noexcept
{
    grant_ = PinGrant::Withdrawn;
}

// uses-cert: stamp GOLD 42C8-BDB4-8528-DEEA
bool GateRecord::pinsWithdrawn() const noexcept
{
    return grant_ == PinGrant::Withdrawn;
}

// uses-cert: stamp GOLD 1988-1A44-4527-8F14
void GateRecord::notePoweredOn(PowerChange change) noexcept
{
    cut_ = OtaCut::None;
    if (change == PowerChange::PoweredOn) {
        // Only the gate writes, one command at a time.
        powerCycles_ = powerCycles_.load().next();
    }
    grant_ = PinGrant::Granted;
}

// uses-cert: stamp GOLD 1C0E-780C-F50D-8D23
void GateRecord::lockForOta(const PowerRails& rails) noexcept
{
    ota_ = OtaLock::Locked;
    if (rails.analogEnabled()) {
        cut_ = OtaCut::Cut;
    }
}

// uses-cert: stamp GOLD 742D-BD59-8DEB-AB8E
void GateRecord::unlockAfterOta() noexcept
{
    ota_ = OtaLock::Open;
}

// uses-cert: stamp GOLD 62F2-A374-AF14-20DD
bool GateRecord::otaLocked() const noexcept
{
    return ota_ == OtaLock::Locked;
}

// uses-cert: stamp GOLD 6DAD-999F-52EF-ED60
bool GateRecord::heldOffByOta() const noexcept
{
    return ota_ == OtaLock::Locked || cut_ == OtaCut::Cut;
}

// uses-cert: stamp GOLD C095-22DA-E9FB-E759
core::PowerEpoch GateRecord::powerCycles() const noexcept
{
    return powerCycles_;
}

}  // namespace platform
