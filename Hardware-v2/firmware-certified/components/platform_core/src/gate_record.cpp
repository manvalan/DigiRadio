// uses-cert: stamp-file GOLD D761-1B5B-CE55-4E06
/// @file
/// Bookkeeping of the analog gate.
#include "platform/gate_record.hpp"

namespace platform {

// uses-cert: stamp GOLD CDE7-9576-CD78-1EF8
void GateRecord::withdrawPins() noexcept
{
    grant_ = PinGrant::Withdrawn;
}

// uses-cert: stamp GOLD A2A2-46E4-3746-0061
bool GateRecord::pinsWithdrawn() const noexcept
{
    return grant_ == PinGrant::Withdrawn;
}

// uses-cert: stamp GOLD CF24-621D-8E47-1CA2
void GateRecord::notePoweredOn(PowerChange change) noexcept
{
    cut_ = OtaCut::None;
    if (change == PowerChange::PoweredOn) {
        // Only the gate writes, one command at a time.
        powerEpoch_ = powerEpoch_.load().next();
    }
    grant_ = PinGrant::Granted;
}

// uses-cert: stamp GOLD 76F8-4FDE-3621-E10D
void GateRecord::lockForOta(const PowerRails& rails) noexcept
{
    ota_ = OtaLock::Locked;
    if (rails.analogEnabled()) {
        cut_ = OtaCut::Cut;
    }
}

// uses-cert: stamp GOLD 53CA-8B6E-A244-1B1C
void GateRecord::unlockAfterOta() noexcept
{
    ota_ = OtaLock::Open;
}

// uses-cert: stamp GOLD E51A-40EC-FEC1-C295
bool GateRecord::otaLocked() const noexcept
{
    return ota_ == OtaLock::Locked;
}

// uses-cert: stamp GOLD 1924-0535-7F80-7210
bool GateRecord::heldOffByOta() const noexcept
{
    return ota_ == OtaLock::Locked || cut_ == OtaCut::Cut;
}

// uses-cert: stamp GOLD 9913-652A-FDD3-263F
core::PowerEpoch GateRecord::powerEpoch() const noexcept
{
    return powerEpoch_;
}

}  // namespace platform
