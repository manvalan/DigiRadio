// uses-cert: stamp-file GOLD 1FDF-9D61-682F-DD6F
/// @file
/// The states of a sleep, moved by requests and by the monotonic clock.
#pragma once

#include <cstddef>

#include "core/periodic.hpp"
#include "svc/sound_hold_port.hpp"
#include "svc/sleep_end.hpp"
#include "svc/sleep_output.hpp"
#include "svc/sleep_ports.hpp"
#include "svc/sleep_timer.hpp"

namespace svc {

/// Runs the sleep on the one task of the services. A failed wake is tried
/// again at the next tick. The sound is held while the fade is under way.
// uses-cert: stamp GOLD F840-84B4-488A-E208
class SleepRunner final : public core::IPeriodic {
public:
    /// All four must outlive this.
    SleepRunner(ISleepInbox& inbox, SleepOutput& output, ISleepEnd& end,
                ISoundHold& fading) noexcept;

    /// Takes the request, lets the time pass, retries a pending wake and
    /// publishes the status.
    void tick(core::Instant<core::ms> now) override;

private:
    /// Applies a request.
    void accept(const SleepRequest& asked, core::Instant<core::ms> now);

    /// Counts from now; a fade has to be undone first.
    void start(SleepMinutes length, core::Instant<core::ms> now);

    /// Gives the sleep up.
    void cancel();

    /// Forgets the timer as the radio goes off: the volume goes back, the
    /// standby stays.
    void stop();

    /// Does what the clock asks for.
    void advance(core::Instant<core::ms> now);

    /// Holds the sound and takes the fade that far.
    void fadeTo(FadeProgress progress);

    /// Asks the switch-off, then sets the chosen volume back under the
    /// mute. Nothing with the supply off.
    void finish(core::Instant<core::ms> now);

    /// Releases the sound and sets the chosen volume back; refused, it
    /// wakes again at the next ticks.
    void restoreVolume();

    /// Tries to bring the sound back.
    void rouse();

    /// Says where the sleep is.
    void publish(core::Instant<core::ms> now);

    ISleepInbox& inbox_;
    SleepOutput& output_;
    ISleepEnd& end_;
    ISoundHold& fading_;
    SleepTimer timer_;
    SleepPhase phase_{SleepPhase::Idle};
    std::size_t failures_{0};
};

}  // namespace svc
