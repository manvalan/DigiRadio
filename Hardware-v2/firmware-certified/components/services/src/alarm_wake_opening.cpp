// uses-cert: stamp-file GOLD A251-B363-8F1B-42C5
/// @file
/// Passes 4 to 6 of the wake sequence.

#include "svc/alarm_wake_opening.hpp"

#include "svc/alarm_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 7921-BF80-B4D0-1DCB
WakeResult WakeOpening::advance(WakePhase phase, const WakeTurn& turn)
{
    if (phase == WakePhase::Resume) {
        ports_.ramp.cancel();
        return WakeStep::Next;
    }
    return phase == WakePhase::Volume ? lower() : wake(turn);
}

// uses-cert: stamp GOLD 4FDE-9F71-7D0C-B336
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

// uses-cert: stamp GOLD BE27-7BF5-A20A-F7B3
WakeResult WakeOpening::wake(const WakeTurn& turn) const
{
    if (!ports_.wake.wake(turn.target, turn.now)) {
        return std::unexpected(AlarmOutcome::WakeRefused);
    }
    return WakeStep::Next;
}

}  // namespace svc
