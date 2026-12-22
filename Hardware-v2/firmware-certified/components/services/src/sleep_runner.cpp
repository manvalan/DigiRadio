// uses-cert: stamp-file GOLD 3EA1-9B59-E884-4611
/// @file
/// The state machine of the sleep.

#include "svc/sleep_runner.hpp"

#include <chrono>

namespace svc {

// uses-cert: stamp GOLD DE60-7DD7-6E36-9D78
SleepRunner::SleepRunner(ISleepInbox& inbox, SleepOutput& output) noexcept
    : inbox_(inbox), output_(output)
{
}

// uses-cert: stamp GOLD 7B7E-04DE-415F-A9C3
void SleepRunner::tick(core::Instant<core::ms> now)
{
    if (const auto asked = inbox_.take()) {
        accept(*asked, now);
    }
    advance(now);
    pursue();
    publish(now);
}

// uses-cert: stamp GOLD 9935-1B04-EDE4-29BA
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

// uses-cert: stamp GOLD AD41-BB92-51D8-78E1
void SleepRunner::start(SleepMinutes length, core::Instant<core::ms> now)
{
    timer_.start(length, now);
    const bool untouched =
        phase_ == SleepPhase::Idle || phase_ == SleepPhase::Running;
    phase_ = untouched ? SleepPhase::Running : SleepPhase::Resuming;
}

// uses-cert: stamp GOLD 433E-8DB1-1894-F9B4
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

// uses-cert: stamp GOLD ED61-461F-0F77-C8F6
void SleepRunner::wake()
{
    if (phase_ == SleepPhase::Standby || phase_ == SleepPhase::Silencing) {
        phase_ = SleepPhase::Resuming;
    }
}

// uses-cert: stamp GOLD 3D60-F664-C722-0580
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

// uses-cert: stamp GOLD 8EB3-42FF-366E-A66C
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

// uses-cert: stamp GOLD 4A93-5547-5D09-3D6D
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

// uses-cert: stamp GOLD 8422-E4E6-AB77-CF1D
void SleepRunner::rouse()
{
    if (!output_.resume()) {
        ++failures_;
        return;
    }
    phase_ = timer_.active() ? SleepPhase::Running : SleepPhase::Idle;
}

// uses-cert: stamp GOLD 8EF5-2EC5-2B7B-734E
void SleepRunner::publish(core::Instant<core::ms> now)
{
    const auto left =
        timer_.remaining(now).value_or(core::Delay<core::ms>{0});
    const auto seconds =
        std::chrono::ceil<std::chrono::seconds>(core::toChrono(left));
    inbox_.publish({phase_, core::fromChrono<core::s>(seconds), failures_});
}

}  // namespace svc
