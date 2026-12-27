// uses-cert: stamp-file GOLD 1FD4-DC49-B82F-77EF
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

/// What the health shows of the sleep in that phase.
// uses-cert: stamp GOLD 233D-9336-6131-3144
power::SleepView viewOf(SleepPhase phase,
                        std::optional<power::SleepRefusal> refused) noexcept
{
    power::SleepView view{std::nullopt, refused};
    if (phase == SleepPhase::Announced) {
        view.shown = power::SleepShown::Announced;
    } else if (phase == SleepPhase::Quieting) {
        view.shown = power::SleepShown::Stopping;
    }
    return view;
}

/// Why the radio comes back after a recheck refused another sleep.
// uses-cert: stamp GOLD 1FCF-1D41-D9B3-9D7C
power::SleepReturn returnAfter(power::SleepRefusal refusal) noexcept
{
    return refusal == power::SleepRefusal::BatteryCritical
               ? power::SleepReturn::BatteryCritical
               : power::SleepReturn::Slept;
}

}  // namespace

/// Takes the ports; touches nothing.
// uses-cert: stamp GOLD 2163-F810-DB6E-78F1
SleepCoordinator::SleepCoordinator(const SleepPorts& ports) noexcept
    : ports_{ports}
{
}

/// A second ask while a sleep runs, or while a switch-off runs, is
/// refused: one owner of the switch-off.
// uses-cert: stamp GOLD 39D4-1EE2-21E0-0844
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
// uses-cert: stamp GOLD 5B68-91F5-21FB-4F33
void SleepCoordinator::tick(core::Instant<core::ms> now)
{
    if (phase_ == SleepPhase::Announced) {
        quietDown(now);
    } else if (phase_ == SleepPhase::Quieting) {
        awaitCut(now);
    } else if (phase_ == SleepPhase::Rechecking) {
        recheck(now);
    }
    ports_.shown.publish(viewOf(phase_, lastRefusal_));
}

// uses-cert: stamp GOLD 51A7-4817-89F1-842C
SleepPhase SleepCoordinator::phase() const noexcept
{
    return phase_;
}

// uses-cert: stamp GOLD 19E6-B3CD-9513-59A9
std::optional<power::SleepRefusal> SleepCoordinator::lastRefusal()
    const noexcept
{
    return lastRefusal_;
}

// uses-cert: stamp GOLD 90D9-30B0-B8B1-3468
std::optional<SleepFailure> SleepCoordinator::lastFailure() const noexcept
{
    return lastFailure_;
}

/// The switch-off is the one of a person, with the cause Sleep.
// uses-cert: stamp GOLD DFDB-F9F5-5161-59A9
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
// uses-cert: stamp GOLD C537-423D-59E5-CC84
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
// uses-cert: stamp GOLD 1F2F-2BF1-7A81-59E5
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
        comeBack(power::SleepReturn::Slept);
    } else if (lasted(since_, now, power::kSleepRecheckWait)) {
        sleepIfAllowed(now);
    }
}

/// The facts are read again: they may have changed since the announce.
// uses-cert: stamp GOLD EB84-67EB-4F59-214E
void SleepCoordinator::sleepIfAllowed(core::Instant<core::ms> now)
{
    const power::SleepFacts facts = ports_.facts.read(now);
    const auto plan = power::planSleep(facts);
    if (!plan) {
        lastRefusal_ = plan.error();
        comeBack(returnAfter(plan.error()));
        return;
    }
    // Every sleep stops what runs again: the loop may have started Wi-Fi
    // or BLE during a recheck.
    prepared_ = Prepared::Yes;
    if (!ports_.port.prepare()) {
        lastFailure_ = SleepFailure::PrepareFailed;
        comeBack(power::SleepReturn::PrepareFailed);
        return;
    }
    afterWake(ports_.port.sleep({plan->wakeAfter}), facts.supply);
}

/// The button and the timer of an alarm restart; PWR_ALERT and the
/// recheck of the battery keep the radio up to decide again.
// uses-cert: stamp GOLD 387C-C63F-CB47-F544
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
    ports_.record.note(power::SleepReturn::Slept);
    ports_.port.restart();
}

/// Undoes what the port stopped, and restarts if it cannot. The reason is
/// kept only when the way back goes through the port.
// uses-cert: stamp GOLD 978F-3272-0124-C93D
void SleepCoordinator::comeBack(power::SleepReturn why)
{
    phase_ = SleepPhase::Awake;
    if (prepared_ == Prepared::No) {
        return;
    }
    prepared_ = Prepared::No;
    ports_.record.note(why);
    if (!ports_.port.resume()) {
        ports_.port.restart();
    }
}


}  // namespace composition
