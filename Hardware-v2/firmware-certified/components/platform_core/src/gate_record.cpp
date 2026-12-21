// uses-cert: stamp-file GOLD E205-8605-C61E-99E4
/// @file
/// Bookkeeping of the analog gate.
#include "platform/gate_record.hpp"

namespace platform {

// uses-cert: stamp GOLD 5FDC-48BB-77E8-61DC
void GateRecord::withdrawPins() noexcept
{
    grant_ = PinGrant::Withdrawn;
}

// uses-cert: stamp GOLD 1088-2193-F50E-544F
bool GateRecord::pinsWithdrawn() const noexcept
{
    return grant_ == PinGrant::Withdrawn;
}

// uses-cert: stamp GOLD 44A4-EDEB-0BF9-90FA
void GateRecord::notePoweredOn(PowerChange change) noexcept
{
    cut_ = OtaCut::None;
    if (change == PowerChange::PoweredOn) {
        ++powerCycles_;
    }
    grant_ = PinGrant::Granted;
}

// uses-cert: stamp GOLD 454D-13FF-B4BB-6DEE
void GateRecord::lockForOta(const PowerRails& rails) noexcept
{
    ota_ = OtaLock::Locked;
    if (rails.analogEnabled()) {
        cut_ = OtaCut::Cut;
    }
}

// uses-cert: stamp GOLD 8B42-64C0-4002-7111
void GateRecord::unlockAfterOta() noexcept
{
    ota_ = OtaLock::Open;
}

// uses-cert: stamp GOLD 203E-68E4-BA85-CDD8
bool GateRecord::otaLocked() const noexcept
{
    return ota_ == OtaLock::Locked;
}

// uses-cert: stamp GOLD C228-BC6D-BD25-8497
bool GateRecord::heldOffByOta() const noexcept
{
    return ota_ == OtaLock::Locked || cut_ == OtaCut::Cut;
}

// uses-cert: stamp GOLD 4C57-1FA8-7A3B-0085
std::uint32_t GateRecord::powerCycles() const noexcept
{
    return powerCycles_;
}

}  // namespace platform
