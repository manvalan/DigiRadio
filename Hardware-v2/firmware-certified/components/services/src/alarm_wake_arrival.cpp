// uses-cert: stamp-file GOLD 6B42-1380-8663-9A03
/// @file
/// Passes 1 to 3 of the wake sequence.

#include "svc/alarm_wake_arrival.hpp"

#include "svc/alarm_wake_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 3AF1-8454-6005-153B
WakeResult WakeArrival::advance(WakePhase phase,
                                const WakeTurn& turn) const
{
    if (phase == WakePhase::Supply) {
        return powerOn(turn.now);
    }
    return phase == WakePhase::Settle ? settle(turn.waited)
                                      : program(turn.waited);
}

// uses-cert: stamp GOLD 8937-206A-F584-9EF4
WakeResult WakeArrival::powerOn(core::Instant<core::ms> now) const
{
    if (supply_.state() != WakeSupplyState::Off) {
        return WakeStep::Next;
    }
    const auto may = supply_.mayPowerOn(now);
    if (!may) {
        return std::unexpected(may.error() == WakeSupplyRefusal::Updating
                                   ? AlarmOutcome::SkippedBusy
                                   : AlarmOutcome::AnalogOff);
    }
    if (!supply_.powerOn(now)) {
        return std::unexpected(AlarmOutcome::SupplyFailed);
    }
    return WakeStep::Powered;
}

// uses-cert: stamp GOLD FCA7-4BC5-9D53-2D40
WakeResult WakeArrival::settle(core::Delay<core::ms> waited) const
{
    if (supply_.state() == WakeSupplyState::On) {
        return WakeStep::Next;
    }
    if (waited >= kAlarmSupplyWait) {
        return std::unexpected(AlarmOutcome::SupplyFailed);
    }
    return WakeStep::Again;
}

// uses-cert: stamp GOLD E2B4-ADD1-0647-A8D7
WakeResult WakeArrival::program(core::Delay<core::ms> waited) const
{
    const bool away = sound_.holds(WakeHold::DspDownload)
        || sound_.holds(WakeHold::SleepFade);
    if (sound_.ready() && !away) {
        return WakeStep::Next;
    }
    if (waited >= kAlarmDspWait) {
        return std::unexpected(AlarmOutcome::Timeout);
    }
    return WakeStep::Again;
}

}  // namespace svc
