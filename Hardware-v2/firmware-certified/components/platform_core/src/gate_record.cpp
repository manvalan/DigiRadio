// uses-cert: stamp-file GOLD DE22-5F00-5782-348F
/// @file
/// Bookkeeping of the analog gate.
#include "platform/gate_record.hpp"

namespace platform {

// uses-cert: stamp GOLD 7147-7A60-AD8F-0020
void GateRecord::withdrawPins() noexcept
{
    pinsWithdrawn_ = true;
}

// uses-cert: stamp GOLD AD42-6083-3190-DA84
bool GateRecord::pinsWithdrawn() const noexcept
{
    return pinsWithdrawn_;
}

// uses-cert: stamp GOLD 64B0-8F3E-C0C5-2B62
void GateRecord::notePoweredOn(PowerChange change) noexcept
{
    cutByOta_ = false;
    if (change == PowerChange::PoweredOn) {
        ++powerCycles_;
    }
    pinsWithdrawn_ = false;
}

// uses-cert: stamp GOLD CB2D-716C-8C24-D19E
void GateRecord::lockForOta(const PowerRails& rails) noexcept
{
    otaLocked_ = true;
    cutByOta_ = cutByOta_ || rails.analogEnabled();
}

// uses-cert: stamp GOLD 9C67-4108-CDE3-9820
void GateRecord::unlockAfterOta() noexcept
{
    otaLocked_ = false;
}

// uses-cert: stamp GOLD 3C92-CE7E-8FD7-9BA9
bool GateRecord::otaLocked() const noexcept
{
    return otaLocked_;
}

// uses-cert: stamp GOLD 4526-7CEF-CFD9-BBF0
bool GateRecord::heldOffByOta() const noexcept
{
    return otaLocked_ || cutByOta_;
}

// uses-cert: stamp GOLD CE42-B4C0-943F-0643
std::uint32_t GateRecord::powerCycles() const noexcept
{
    return powerCycles_;
}

}  // namespace platform
