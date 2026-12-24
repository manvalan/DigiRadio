// uses-cert: stamp-file GOLD 8AAF-FF01-2622-670F
/// @file
/// Bookkeeping of the analog gate.
#include "platform/gate_record.hpp"

namespace platform {

// uses-cert: stamp GOLD FD49-65D0-E44F-B3C0
void GateRecord::withdrawPins() noexcept
{
    grant_ = PinGrant::Withdrawn;
}

// uses-cert: stamp GOLD 1AB8-8D8B-886C-3AEE
bool GateRecord::pinsWithdrawn() const noexcept
{
    return grant_ == PinGrant::Withdrawn;
}

// uses-cert: stamp GOLD C327-5544-9E68-1B17
void GateRecord::notePoweredOn(PowerChange change) noexcept
{
    cut_ = OtaCut::None;
    if (change == PowerChange::PoweredOn) {
        // Only the gate writes, one command at a time.
        powerEpoch_ = powerEpoch_.load().next();
    }
    grant_ = PinGrant::Granted;
}

// uses-cert: stamp GOLD D5EF-CB69-E29D-73CE
void GateRecord::lockForOta(const PowerRails& rails) noexcept
{
    ota_ = OtaLock::Locked;
    if (rails.analogEnabled()) {
        cut_ = OtaCut::Cut;
    }
}

// uses-cert: stamp GOLD 219D-8DDD-3868-8503
void GateRecord::unlockAfterOta() noexcept
{
    ota_ = OtaLock::Open;
}

// uses-cert: stamp GOLD 6599-96A9-C891-D6F3
bool GateRecord::otaLocked() const noexcept
{
    return ota_ == OtaLock::Locked;
}

// uses-cert: stamp GOLD A473-65C8-B87E-9B32
bool GateRecord::heldOffByOta() const noexcept
{
    return ota_ == OtaLock::Locked || cut_ == OtaCut::Cut;
}

// uses-cert: stamp GOLD 7658-F602-5852-FF04
core::PowerEpoch GateRecord::powerEpoch() const noexcept
{
    return powerEpoch_;
}

}  // namespace platform
