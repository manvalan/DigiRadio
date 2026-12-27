// uses-cert: stamp-file GOLD C585-C721-F5C0-1223
/// @file
/// The one alarm that wakes or rings.

#include "svc/alarm_ringer.hpp"

#include <algorithm>

namespace svc {

namespace {

/// What plays for that alarm, as the sequence has just written in the
/// journal: the station after Started, the beep after any other outcome.
// uses-cert: stamp GOLD 4343-B530-C629-DE83
AlarmVoice voiceOf(const AlarmJournal& journal, AlarmId id) noexcept
{
    const bool station = std::ranges::any_of(
        journal.entries(), [id](const auto& entry) {
            return entry && entry->id == id
                && entry->outcome == AlarmOutcome::Started;
        });
    return station ? AlarmVoice::Station : AlarmVoice::Beep;
}

}  // namespace

// uses-cert: stamp GOLD 4313-160E-36B1-F120
AlarmRinger::AlarmRinger(const WakePorts& ports) noexcept
    : ports_(ports), sequence_(ports)
{
}

/// The alarm goes on the same when the journal cannot be written.
// uses-cert: stamp GOLD 7124-BFB3-8779-99D9
void AlarmRinger::note(const DueAlarm& due, AlarmOutcome outcome)
{
    static_cast<void>(
        ports_.journal.record({due.entry.id, due.minute, outcome}));
}

// uses-cert: stamp GOLD B26D-34BD-063F-876E
void AlarmRinger::supersede()
{
    if (due_) {
        end(AlarmOutcome::Superseded);
    }
}

// uses-cert: stamp GOLD 1E7C-0E4B-BDA0-12D5
void AlarmRinger::ring(const DueAlarm& due, core::Instant<core::ms> now)
{
    due_.emplace(due);
    session_.reset();
    sequence_.begin(due, now);
}

// uses-cert: stamp GOLD D748-41E3-92C2-A7B8
void AlarmRinger::switchOff(const DueAlarm& due,
                            core::Instant<core::ms> now)
{
    if (due_) {
        sequence_.close(now);
        supersede();
        note(due, AlarmOutcome::TurnedOff);
        return;
    }
    const bool taken = ports_.output.standby.enter().has_value();
    note(due, taken ? AlarmOutcome::TurnedOff : AlarmOutcome::AudioFailed);
}

// uses-cert: stamp GOLD F509-F986-EC84-F864
void AlarmRinger::stop(core::Instant<core::ms> now)
{
    if (due_) {
        sequence_.close(now);
        end(AlarmOutcome::Stopped);
    }
}

/// A closing still going on is dropped too: it would undo the command.
// uses-cert: stamp GOLD D6C5-0F5B-98F3-28D6
void AlarmRinger::takeOver()
{
    sequence_.cancel();
    if (due_) {
        end(AlarmOutcome::TakenOver);
    }
}

/// A sequence that is neither waking nor ringing has failed and has written
/// why.
// uses-cert: stamp GOLD DED1-2F7E-DC98-4642
void AlarmRinger::drive(core::Instant<core::ms> now)
{
    const WakeProgress progress = sequence_.advance(now);
    if (!due_) {
        return;
    }
    if (progress == WakeProgress::Ringing) {
        play(now);
    } else if (progress != WakeProgress::Waking) {
        forget();
    }
}

// uses-cert: stamp GOLD 886F-B1D9-3E6B-7CAE
AlarmPhase AlarmRinger::phase() const
{
    if (!due_) {
        return AlarmPhase::Idle;
    }
    if (session_) {
        return session_->arrived() ? AlarmPhase::Playing
                                   : AlarmPhase::Ramping;
    }
    return ports_.power.supply.state() == WakeSupplyState::On
               ? AlarmPhase::Starting
               : AlarmPhase::WaitingSupply;
}

// uses-cert: stamp GOLD 5DAB-1047-059F-F694
void AlarmRinger::play(core::Instant<core::ms> now)
{
    if (!session_) {
        session_.emplace(due_->entry.alarm.spec().sound,
                         voiceOf(ports_.journal.journal(), due_->entry.id),
                         now);
    }
    if (ports_.power.supply.state() == WakeSupplyState::Off) {
        sequence_.cancel();
        end(AlarmOutcome::AnalogOff);
        return;
    }
    const SessionStep step = session_->advance(now);
    if (step.action == SessionAction::Finished) {
        sequence_.close(now);
        end(AlarmOutcome::Completed);
    } else if (step.action == SessionAction::SetVolume
               && ports_.output.volume.setVolume(step.level)) {
        session_->confirm(step.level);
    }
}

// uses-cert: stamp GOLD 9745-04F6-66CF-5B69
void AlarmRinger::end(AlarmOutcome outcome)
{
    note(*due_, outcome);
    forget();
}

// uses-cert: stamp GOLD CAAA-B93D-559A-4AAC
void AlarmRinger::forget() noexcept
{
    due_.reset();
    session_.reset();
}

}  // namespace svc
