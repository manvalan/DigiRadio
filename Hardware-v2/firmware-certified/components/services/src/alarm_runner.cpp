// uses-cert: stamp-file GOLD 9112-2442-1F06-C7D3
/// @file
/// The alarms of the radio.

#include "svc/alarm_runner.hpp"

#include <algorithm>

namespace svc {

// uses-cert: stamp GOLD 12A6-B0FE-E6A7-9525
AlarmRunner::AlarmRunner(const AlarmRunnerPorts& ports) noexcept
    : ports_(ports), ringer_(ports.wake)
{
}

// uses-cert: stamp GOLD BDC9-F30A-9BB0-34EE
void AlarmRunner::tick(core::Instant<core::ms> now)
{
    handleRequest(now);
    const auto stamp = ports_.clock.now();
    launch(collectDue(stamp), now);
    ringer_.drive(now);
    publish(stamp);
}

// uses-cert: stamp GOLD A523-D82D-2333-328D
void AlarmRunner::userTookOver() noexcept
{
    request_.store(Request::TookOver);
}

// uses-cert: stamp GOLD 1C47-9A64-378D-7FED
void AlarmRunner::stop() noexcept { request_.store(Request::Stop); }

// uses-cert: stamp GOLD DB1E-429F-4E3D-E6CF
AlarmStatus AlarmRunner::status() const
{
    const std::lock_guard lock(mutex_);
    return status_;
}

// uses-cert: stamp GOLD 44C1-FB12-B854-63FA
bool AlarmRunner::underWay() const
{
    return status().phase != AlarmPhase::Idle;
}

// uses-cert: stamp GOLD 7F72-6EF6-B3ED-CF3B
void AlarmRunner::handleRequest(core::Instant<core::ms> now)
{
    const Request asked = request_.exchange(Request::None);
    if (asked == Request::TookOver) {
        ringer_.takeOver();
    } else if (asked == Request::Stop) {
        ringer_.stop(now);
    }
}

// uses-cert: stamp GOLD 6A0F-2B89-DE49-1303
std::vector<DueAlarm> AlarmRunner::collectDue(
    const std::expected<LocalStamp, ClockError>& stamp)
{
    // A read that failed is tried again; the condition tells how it went.
    if (ports_.store.condition() == AlarmStoreCondition::NotLoaded) {
        static_cast<void>(ports_.store.load());
    }
    if (!stamp) {
        trigger_.forget();
        return {};
    }
    trigger_.advance(*stamp);
    return trigger_.due(ports_.store.snapshot(),
                        ports_.wake.journal.journal());
}

// uses-cert: stamp GOLD 4A1B-FD0B-0D80-F9BE
void AlarmRunner::launch(const std::vector<DueAlarm>& due,
                         core::Instant<core::ms> now)
{
    if (due.empty()) {
        return;
    }
    const auto winner = std::ranges::max_element(due, {}, &DueAlarm::minute);
    const bool turnsOn =
        winner->entry.alarm.spec().action == AlarmAction::TurnOn;
    if (turnsOn) {
        // The sleep refuses only a start: a yield is always taken.
        static_cast<void>(ports_.sleep.request(SleepYield{}));
        ringer_.supersede();
    }
    skipAllBut(*winner, due);
    // Written before acting, so a panic does not ring it again.
    ringer_.note(*winner, AlarmOutcome::Triggered);
    if (turnsOn) {
        ringer_.ring(*winner, now);
    } else {
        ringer_.switchOff(*winner, now);
    }
}

// uses-cert: stamp GOLD 7B0E-ED21-26A2-4072
void AlarmRunner::skipAllBut(const DueAlarm& served,
                             const std::vector<DueAlarm>& due)
{
    for (const DueAlarm& other : due) {
        if (&other != &served) {
            ringer_.note(other, AlarmOutcome::Superseded);
        }
    }
}

// uses-cert: stamp GOLD 5610-E8CF-16EF-56E3
void AlarmRunner::publish(
    const std::expected<LocalStamp, ClockError>& stamp)
{
    AlarmStatus seen{.phase = ringer_.phase(),
                     .last = ports_.wake.journal.journal().latest(),
                     .store = ports_.store.condition()};
    if (stamp) {
        seen.next = ports_.store.snapshot().next(*stamp);
        seen.clock = ClockState::Synced;
    }
    const std::lock_guard lock(mutex_);
    status_ = seen;
}

}  // namespace svc
