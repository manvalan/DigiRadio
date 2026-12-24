// uses-cert: stamp-file GOLD 4270-BB34-0E71-E8EC
/// @file
/// The states of a sleep, moved by requests and by the monotonic clock.
#pragma once

#include <cstddef>

#include "core/periodic.hpp"
#include "svc/sleep_output.hpp"
#include "svc/sleep_ports.hpp"
#include "svc/sleep_timer.hpp"

namespace svc {

/// Runs the sleep on the one task of the services. A failed command is
/// tried again at the next tick.
// uses-cert: stamp GOLD ACD6-BA3C-132F-CBB6
class SleepRunner final : public core::IPeriodic {
public:
    /// Both must outlive this.
    SleepRunner(ISleepInbox& inbox, SleepOutput& output) noexcept;

    /// Takes the request, lets the time pass, retries what is pending and
    /// publishes the status.
    void tick(core::Instant<core::ms> now) override;

private:
    /// Applies a request.
    void accept(const SleepRequest& asked, core::Instant<core::ms> now);

    /// Counts from now; a fade or a standby has to be undone first.
    void start(SleepMinutes length, core::Instant<core::ms> now);

    /// Gives the sleep up; it does not wake a radio in standby.
    void cancel();

    /// Asks for sound again once the time is up.
    void wake();

    /// Does what the clock asks for.
    void advance(core::Instant<core::ms> now);

    /// Goes on with what is not done yet.
    void pursue();

    /// Tries to go to standby.
    void settle();

    /// Tries to bring the sound back.
    void rouse();

    /// Says where the sleep is.
    void publish(core::Instant<core::ms> now);

    ISleepInbox& inbox_;
    SleepOutput& output_;
    SleepTimer timer_;
    SleepPhase phase_{SleepPhase::Idle};
    std::size_t failures_{0};
};

}  // namespace svc
