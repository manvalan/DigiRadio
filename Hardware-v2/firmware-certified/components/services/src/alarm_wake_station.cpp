// uses-cert: stamp-file GOLD 459D-C047-539A-EF32
/// @file
/// Pass 7 of the wake sequence.

#include "svc/alarm_wake_station.hpp"

#include <algorithm>
#include <array>
#include <variant>

#include "svc/alarm_wake_constants.hpp"
#include "svc/station_index.hpp"

namespace svc {

namespace {

/// Every reason that can hold the sound.
constexpr std::array kHolds{WakeHold::Stopping, WakeHold::SleepFade,
    WakeHold::DspDownload, WakeHold::Ota, WakeHold::Restart,
    WakeHold::Standby};

/// The radio source that plays the target.
// uses-cert: stamp GOLD E386-BC80-8E18-ABFC
AudioSource bandOf(const TuneTarget& target)
{
    return std::holds_alternative<DabTarget>(target) ? AudioSource::Dab
                                                     : AudioSource::Fm;
}

}  // namespace

// uses-cert: stamp GOLD BC57-5F37-DB0F-23BE
WakeResult WakeStation::advance(WakePhase phase,
                                const WakeTurn& turn) const
{
    if (held()) {
        return WakeStep::Again;
    }
    return phase == WakePhase::Source ? select(turn) : tune(turn);
}

// uses-cert: stamp GOLD C015-CB83-BF4A-DE1E
WakeResult WakeStation::select(const WakeTurn& turn) const
{
    if (!turn.target) {
        return beep(WakeStep::Beep);
    }
    if (gone(*turn.target)) {
        return beep(WakeStep::BeepForGone);
    }
    return ports_.source.select(bandOf(*turn.target)) ? WakeStep::Next
                                                      : WakeStep::Again;
}

// uses-cert: stamp GOLD 7CF7-0386-FF16-51BF
WakeResult WakeStation::tune(const WakeTurn& turn) const
{
    if (turn.ring != AlarmOutcome::Started) {
        return WakeStep::Next;
    }
    const auto tuned = ports_.tuner.tune(*turn.target);
    if (tuned) {
        return WakeStep::Next;
    }
    if (tuned.error() == TuneError::NotReady
        && turn.waited < kAlarmTuneWait) {
        return WakeStep::Again;
    }
    return beep(WakeStep::Beep);
}

// uses-cert: stamp GOLD DCB0-C5DD-4988-0101
WakeResult WakeStation::beep(WakeStep step) const
{
    if (!ports_.source.select(AudioSource::Beep)) {
        return std::unexpected(AlarmOutcome::TuneFailed);
    }
    return step;
}

// uses-cert: stamp GOLD 4CA1-D85A-798B-55B2
bool WakeStation::held() const
{
    return std::ranges::any_of(kHolds, [this](WakeHold reason) {
        return sound_.holds(reason);
    });
}

// uses-cert: stamp GOLD 2EAA-080E-4C52-6366
bool WakeStation::gone(const TuneTarget& target) const
{
    return ports_.stations.condition() == StationListCondition::Loaded
        && !StationIndex::positionOf(ports_.stations.list(), target);
}

}  // namespace svc
