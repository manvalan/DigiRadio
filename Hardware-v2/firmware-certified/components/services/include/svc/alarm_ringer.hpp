// uses-cert: stamp-file GOLD 74C8-9BBF-BB44-B64B
/// @file
/// The one alarm that wakes or rings, from its firing to its end.
#pragma once

#include <optional>

#include "core/point.hpp"
#include "svc/alarm_runner_ports.hpp"
#include "svc/alarm_session.hpp"
#include "svc/alarm_trigger.hpp"
#include "svc/alarm_wake_sequence.hpp"

namespace svc {

/// Drives the wake sequence and then the session of one alarm, and writes
/// how it ended, once. A second alarm takes the place of the first. It runs
/// on one task.
// uses-cert: stamp GOLD 9C68-3835-72CB-8948
class AlarmRinger final {
public:
    /// The ports must outlive this.
    explicit AlarmRinger(const WakePorts& ports) noexcept;

    /// Writes that outcome of that firing.
    void note(const DueAlarm& due, AlarmOutcome outcome);

    /// The alarm under way, if any, gives way to another: Superseded.
    void supersede();

    /// Starts to wake for that alarm.
    void ring(const DueAlarm& due, core::Instant<core::ms> now);

    /// A switch-off alarm: closes the alarm under way, or else takes the
    /// standby.
    void switchOff(const DueAlarm& due, core::Instant<core::ms> now);

    /// Closes the alarm under way: Stopped.
    void stop(core::Instant<core::ms> now);

    /// A person took the sound: nothing more is asked, TakenOver.
    void takeOver();

    /// One round of the wake, of the session or of the closing.
    void drive(core::Instant<core::ms> now);

    /// Where the alarm under way is.
    [[nodiscard]] AlarmPhase phase() const;

private:
    /// One round of a ringing alarm.
    void play(core::Instant<core::ms> now);

    /// Writes the outcome of the alarm under way and forgets it.
    void end(AlarmOutcome outcome);

    void forget() noexcept;

    WakePorts ports_;
    WakeSequence sequence_;
    /// The alarm that wakes or rings.
    std::optional<DueAlarm> due_{};
    /// Present once the sound is on.
    std::optional<AlarmSession> session_{};
};

}  // namespace svc
