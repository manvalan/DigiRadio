// uses-cert: stamp-file GOLD 6B42-1380-8663-9A03
/// @file
/// Passes 1 to 3 of the wake sequence.

#include "svc/alarm_wake_arrival.hpp"

#include "svc/alarm_wake_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD CC07-0908-B448-8E0E
WakeResult WakeArrival::advance(WakePhase phase,
                                const WakeTurn& turn) const
{
    if (phase == WakePhase::Supply) {
        return powerOn(turn.now);
    }
    return phase == WakePhase::Settle ? settle(turn.waited)
                                      : program(turn.waited);
}

// uses-cert: stamp GOLD 5C36-A7F7-6A94-18AD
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

// uses-cert: stamp GOLD C475-B2FA-B3CC-DB90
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

// uses-cert: stamp GOLD D730-3DA3-596A-B02F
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
