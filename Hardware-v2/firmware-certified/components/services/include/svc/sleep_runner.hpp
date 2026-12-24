// uses-cert: stamp-file GOLD AE94-8E76-F99F-831A
/// @file
/// The states of a sleep, moved by requests and by the monotonic clock.
#pragma once

#include <cstddef>

#include "core/periodic.hpp"
#include "svc/sleep_end.hpp"
#include "svc/sleep_output.hpp"
#include "svc/sleep_ports.hpp"
#include "svc/sleep_timer.hpp"

namespace svc {

/// Runs the sleep on the one task of the services. A failed wake is tried
/// again at the next tick.
// uses-cert: stamp GOLD F3F7-06FD-8613-899E
class SleepRunner final : public core::IPeriodic {
public:
    /// All three must outlive this.
    SleepRunner(ISleepInbox& inbox, SleepOutput& output,
                ISleepEnd& end) noexcept;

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

    /// Does what the clock asks for.
    void advance(core::Instant<core::ms> now);

    /// Asks the switch-off, then sets the chosen volume back under the
    /// mute. Nothing with the supply off.
    void finish(core::Instant<core::ms> now);

    /// Tries to bring the sound back.
    void rouse();

    /// Says where the sleep is.
    void publish(core::Instant<core::ms> now);

    ISleepInbox& inbox_;
    SleepOutput& output_;
    ISleepEnd& end_;
    SleepTimer timer_;
    SleepPhase phase_{SleepPhase::Idle};
    std::size_t failures_{0};
};

}  // namespace svc
