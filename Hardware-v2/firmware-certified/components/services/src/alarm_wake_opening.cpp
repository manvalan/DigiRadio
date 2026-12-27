// uses-cert: stamp-file GOLD 606E-6278-0378-C7EC
/// @file
/// Passes 4 to 6 of the wake sequence.

#include "svc/alarm_wake_opening.hpp"

#include "svc/alarm_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD F614-4289-C7BE-948F
WakeResult WakeOpening::advance(WakePhase phase)
{
    if (phase == WakePhase::Resume) {
        ports_.ramp.cancel();
        return WakeStep::Next;
    }
    return phase == WakePhase::Volume ? lower() : wake();
}

// uses-cert: stamp GOLD 74F3-BD5E-1BDD-B01B
WakeResult WakeOpening::lower() const
{
    const auto level = ports_.sound.volume();
    if (!level) {
        return std::unexpected(AlarmOutcome::VolumeUnknown);
    }
    if (level->value() <= kAlarmRampStart.value()) {
        return WakeStep::Next;
    }
    return ports_.volume.setVolume(kAlarmRampStart) ? WakeStep::Next
                                                    : WakeStep::Again;
}

// uses-cert: stamp GOLD B8D3-3825-19B0-325B
WakeResult WakeOpening::wake() const
{
    if (!ports_.wake.wake()) {
        return std::unexpected(AlarmOutcome::WakeRefused);
    }
    return WakeStep::Next;
}

}  // namespace svc
