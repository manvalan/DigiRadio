// uses-cert: stamp-file GOLD DB2C-BEBC-1D51-5125
/// @file
/// The light sleep asked by the long press.
#include "composition/sleep_coordinator.hpp"

#include "power/sleep_constants.hpp"
#include "power/sleep_plan.hpp"

namespace composition {

namespace {

/// Whether a phase begun then has lasted that long at that instant.
// uses-cert: stamp GOLD 036C-C236-6043-30AA
bool lasted(std::optional<core::Instant<core::ms>> since,
            core::Instant<core::ms> now, core::Delay<core::ms> wait) noexcept
{
    return since && now - *since >= wait;
}

}  // namespace

/// Takes the ports; touches nothing.
// uses-cert: stamp GOLD 6728-82E3-6CFD-5ABE
SleepCoordinator::SleepCoordinator(const SleepPorts& ports) noexcept
    : ports_{ports}
{
}

/// A second ask while a sleep runs, or while a switch-off runs, is
/// refused: one owner of the switch-off.
// uses-cert: stamp GOLD CCD2-CDA4-1C03-5279
std::expected<void, power::SleepRefusal> SleepCoordinator::ask(
    core::Instant<core::ms> now)
{
    if (phase_ != SleepPhase::Awake || ports_.quiet.stopping()) {
        lastRefusal_ = power::SleepRefusal::StillStopping;
        return std::unexpected{*lastRefusal_};
    }
    const auto plan = power::planSleep(ports_.facts.read(now));
    if (!plan) {
        lastRefusal_ = plan.error();
        return std::unexpected{plan.error()};
    }
    lastRefusal_.reset();
    lastFailure_.reset();
    phase_ = SleepPhase::Announced;
    since_ = now;
    return {};
}

/// One step of the phase under way.
// uses-cert: stamp GOLD 67C0-B250-A0A0-533A
void SleepCoordinator::tick(core::Instant<core::ms> now)
{
    if (phase_ == SleepPhase::Announced) {
        quietDown(now);
    } else if (phase_ == SleepPhase::Quieting) {
        awaitCut(now);
    } else if (phase_ == SleepPhase::Rechecking) {
        recheck(now);
    }
}

// uses-cert: stamp GOLD E5EE-B798-B123-FF33
SleepPhase SleepCoordinator::phase() const noexcept
{
    return phase_;
}

// uses-cert: stamp GOLD EA85-280C-E685-9D69
std::optional<power::SleepRefusal> SleepCoordinator::lastRefusal()
    const noexcept
{
    return lastRefusal_;
}

// uses-cert: stamp GOLD 3656-4502-D6D0-B5B9
std::optional<SleepFailure> SleepCoordinator::lastFailure() const noexcept
{
    return lastFailure_;
}

/// The switch-off is the one of a person, with the cause Sleep.
// uses-cert: stamp GOLD 9FEA-F1CD-B2AD-1B3A
void SleepCoordinator::quietDown(core::Instant<core::ms> now)
{
    if (!lasted(since_, now, power::kSleepAnnounce)) {
        return;
    }
    ports_.quiet.begin({power::OffCause::Sleep, commands::Channel::Button},
                       now);
    phase_ = SleepPhase::Quieting;
    since_ = now;
}

/// Never a sleep with the supplies up: the cut must be seen first.
// uses-cert: stamp GOLD E0A2-A7BC-EA65-268E
void SleepCoordinator::awaitCut(core::Instant<core::ms> now)
{
    if (!ports_.quiet.stopping() &&
        ports_.analog.state(now).state == power::AnalogState::Off) {
        sleepIfAllowed(now);
    } else if (lasted(since_, now, power::kSleepCutWait)) {
        lastFailure_ = SleepFailure::CutFailed;
        phase_ = SleepPhase::Awake;
    }
}

/// Up without a restart until the latch of the battery is fresh.
// uses-cert: stamp GOLD BBF6-620C-20E8-4161
void SleepCoordinator::recheck(core::Instant<core::ms> now)
{
    // The sleep froze the loop: its first round after the wake starts the
    // wait.
    if (!since_) {
        since_ = now;
        return;
    }
    if (ports_.analog.state(now).state != power::AnalogState::Off) {
        // Someone switched the radio on meanwhile: it stays awake.
        comeBack();
    } else if (lasted(since_, now, power::kSleepRecheckWait)) {
        sleepIfAllowed(now);
    }
}

/// The facts are read again: they may have changed since the announce.
// uses-cert: stamp GOLD 9BE4-2271-C764-438C
void SleepCoordinator::sleepIfAllowed(core::Instant<core::ms> now)
{
    const power::SleepFacts facts = ports_.facts.read(now);
    const auto plan = power::planSleep(facts);
    if (!plan) {
        lastRefusal_ = plan.error();
        comeBack();
        return;
    }
    // Every sleep stops what runs again: the loop may have started Wi-Fi
    // or BLE during a recheck.
    prepared_ = Prepared::Yes;
    if (!ports_.port.prepare()) {
        lastFailure_ = SleepFailure::PrepareFailed;
        comeBack();
        return;
    }
    afterWake(ports_.port.sleep({plan->wakeAfter}), facts.supply);
}

/// The button and the timer of an alarm restart; PWR_ALERT and the
/// recheck of the battery keep the radio up to decide again.
// uses-cert: stamp GOLD 0DAF-1EF8-5948-CC06
void SleepCoordinator::afterWake(platform::WakeCause cause,
                                 power::ExternalPower supply)
{
    const bool onTheBattery = supply != power::ExternalPower::Present;
    if (cause == platform::WakeCause::PowerAlert ||
        (cause == platform::WakeCause::Timer && onTheBattery)) {
        phase_ = SleepPhase::Rechecking;
        since_.reset();
        return;
    }
    // The touch that woke the radio ends here: the restart consumes it.
    prepared_ = Prepared::No;
    phase_ = SleepPhase::Awake;
    ports_.port.restart();
}

/// Undoes what the port stopped, and restarts if it cannot.
// uses-cert: stamp GOLD F369-77AD-D8A0-884F
void SleepCoordinator::comeBack()
{
    phase_ = SleepPhase::Awake;
    if (prepared_ == Prepared::No) {
        return;
    }
    prepared_ = Prepared::No;
    if (!ports_.port.resume()) {
        ports_.port.restart();
    }
}


}  // namespace composition
