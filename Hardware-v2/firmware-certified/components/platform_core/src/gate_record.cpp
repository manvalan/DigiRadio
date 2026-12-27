// uses-cert: stamp-file GOLD 11B1-000F-554F-9797
/// @file
/// Bookkeeping of the analog gate.
#include "platform/gate_record.hpp"

namespace platform {

// uses-cert: stamp GOLD 5583-AD22-448D-E0A6
void GateRecord::withdrawPins() noexcept
{
    grant_ = PinGrant::Withdrawn;
}

// uses-cert: stamp GOLD 7DC0-CF5A-FAE0-E41A
bool GateRecord::pinsWithdrawn() const noexcept
{
    return grant_ == PinGrant::Withdrawn;
}

// uses-cert: stamp GOLD C74E-3BF2-2F97-CDD1
void GateRecord::notePoweredOn(
    PowerChange change, core::PoweredBy cause) noexcept
{
    cut_ = OtaCut::None;
    if (change == PowerChange::PoweredOn) {
        // Only the gate writes, one command at a time.
        powerEpoch_ = powerEpoch_.load().next(cause);
    }
    grant_ = PinGrant::Granted;
}

// uses-cert: stamp GOLD D426-DAED-32B9-68E5
void GateRecord::lockForOta(const PowerRails& rails) noexcept
{
    ota_ = OtaLock::Locked;
    if (rails.analogEnabled()) {
        cut_ = OtaCut::Cut;
    }
}

// uses-cert: stamp GOLD B9E5-4A13-9A50-CB3C
void GateRecord::unlockAfterOta() noexcept
{
    ota_ = OtaLock::Open;
}

// uses-cert: stamp GOLD D5B6-C0BD-CBD6-29A1
bool GateRecord::otaLocked() const noexcept
{
    return ota_ == OtaLock::Locked;
}

// uses-cert: stamp GOLD BE55-3280-AD56-80A1
bool GateRecord::heldOffByOta() const noexcept
{
    return ota_ == OtaLock::Locked || cut_ == OtaCut::Cut;
}

// uses-cert: stamp GOLD 5DFA-CEE9-709E-163A
core::PowerEpoch GateRecord::powerEpoch() const noexcept
{
    return powerEpoch_;
}

}  // namespace platform
