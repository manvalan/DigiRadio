// uses-cert: stamp-file GOLD 6D23-A0AF-7021-D4BB
/// @file
/// The state machine of the sleep.

#include "svc/sleep_runner.hpp"

#include <chrono>

namespace svc {

// uses-cert: stamp GOLD 9762-3BC0-2BF8-BF72
SleepRunner::SleepRunner(ISleepInbox& inbox, SleepOutput& output) noexcept
    : inbox_(inbox), output_(output)
{
}

// uses-cert: stamp GOLD 16AA-03F6-17CE-0BBC
void SleepRunner::tick(core::Instant<core::ms> now)
{
    if (const auto asked = inbox_.take()) {
        accept(*asked, now);
    }
    advance(now);
    pursue();
    publish(now);
}

// uses-cert: stamp GOLD 5C95-CAD5-D9C3-1BE5
void SleepRunner::accept(const SleepRequest& asked,
                         core::Instant<core::ms> now)
{
    if (const auto* const begin = std::get_if<SleepStart>(&asked)) {
        start(begin->minutes, now);
    } else if (std::holds_alternative<SleepCancel>(asked)) {
        cancel();
    } else if (std::holds_alternative<SleepWake>(asked)) {
        wake();
    } else {
        timer_.cancel();
        phase_ = SleepPhase::Idle;
    }
}

// uses-cert: stamp GOLD 5B23-EF6F-3C37-6990
void SleepRunner::start(SleepMinutes length, core::Instant<core::ms> now)
{
    timer_.start(length, now);
    const bool untouched =
        phase_ == SleepPhase::Idle || phase_ == SleepPhase::Running;
    phase_ = untouched ? SleepPhase::Running : SleepPhase::Resuming;
}

// uses-cert: stamp GOLD 3C22-C63E-3FC1-AB26
void SleepRunner::cancel()
{
    if (phase_ == SleepPhase::Standby) {
        return;
    }
    timer_.cancel();
    const bool untouched =
        phase_ == SleepPhase::Idle || phase_ == SleepPhase::Running;
    phase_ = untouched ? SleepPhase::Idle : SleepPhase::Resuming;
}

// uses-cert: stamp GOLD E6C2-2526-C64B-DB3F
void SleepRunner::wake()
{
    if (phase_ == SleepPhase::Standby || phase_ == SleepPhase::Silencing) {
        phase_ = SleepPhase::Resuming;
    }
}

// uses-cert: stamp GOLD 7013-C44E-84B9-2CFE
void SleepRunner::advance(core::Instant<core::ms> now)
{
    const SleepStep step = timer_.tick(now);
    if (std::holds_alternative<StandbyStep>(step)) {
        phase_ = SleepPhase::Silencing;
        return;
    }
    const auto* const fading = std::get_if<FadeStep>(&step);
    if (fading == nullptr || phase_ == SleepPhase::Resuming) {
        return;
    }
    phase_ = SleepPhase::Fading;
    if (!output_.fade(fading->progress)) {
        ++failures_;
    }
}

// uses-cert: stamp GOLD 1A94-9E15-B97C-709C
void SleepRunner::pursue()
{
    if (phase_ == SleepPhase::Silencing) {
        settle();
    } else if (phase_ == SleepPhase::Resuming) {
        rouse();
    } else if (phase_ == SleepPhase::Standby && !output_.powered()) {
        phase_ = SleepPhase::Idle;
    }
}

// uses-cert: stamp GOLD 25D0-866F-89C9-9896
void SleepRunner::settle()
{
    const auto outcome = output_.silence();
    if (!outcome) {
        ++failures_;
        return;
    }
    phase_ = *outcome == SilenceOutcome::Silenced ? SleepPhase::Standby
                                                  : SleepPhase::Idle;
}

// uses-cert: stamp GOLD 6845-335E-1EA6-DBE4
void SleepRunner::rouse()
{
    if (!output_.resume()) {
        ++failures_;
        return;
    }
    phase_ = timer_.active() ? SleepPhase::Running : SleepPhase::Idle;
}

// uses-cert: stamp GOLD 94E2-D9FA-1DE9-E339
void SleepRunner::publish(core::Instant<core::ms> now)
{
    const auto left =
        timer_.remaining(now).value_or(core::Delay<core::ms>{0});
    const auto seconds =
        std::chrono::ceil<std::chrono::seconds>(core::toChrono(left));
    inbox_.publish({phase_, core::fromChrono<core::s>(seconds), failures_});
}

}  // namespace svc
