// uses-cert: stamp-file GOLD D7A0-D30C-1320-71C9
/// @file
/// The state machine of the sleep.

#include "svc/sleep_runner.hpp"

#include <chrono>

namespace svc {

// uses-cert: stamp GOLD 2B6D-1BAD-3E39-2D0E
SleepRunner::SleepRunner(ISleepInbox& inbox, SleepOutput& output,
                         ISleepEnd& end) noexcept
    : inbox_(inbox), output_(output), end_(end)
{
}

// uses-cert: stamp GOLD D401-6121-2D50-38B0
void SleepRunner::tick(core::Instant<core::ms> now)
{
    if (const auto asked = inbox_.take()) {
        accept(*asked, now);
    }
    advance(now);
    if (phase_ == SleepPhase::Resuming) {
        rouse();
    }
    publish(now);
}

// uses-cert: stamp GOLD F42F-368D-A3A4-0948
void SleepRunner::accept(const SleepRequest& asked,
                         core::Instant<core::ms> now)
{
    if (const auto* const begin = std::get_if<SleepStart>(&asked)) {
        start(begin->minutes, now);
    } else if (std::holds_alternative<SleepCancel>(asked)) {
        cancel();
    } else {
        timer_.cancel();
        phase_ = SleepPhase::Idle;
    }
}

// uses-cert: stamp GOLD 71BC-AD4B-CC7D-D5C8
void SleepRunner::start(SleepMinutes length, core::Instant<core::ms> now)
{
    timer_.start(length, now);
    const bool untouched =
        phase_ == SleepPhase::Idle || phase_ == SleepPhase::Running;
    phase_ = untouched ? SleepPhase::Running : SleepPhase::Resuming;
}

// uses-cert: stamp GOLD A14C-C2DB-8287-4B58
void SleepRunner::cancel()
{
    timer_.cancel();
    const bool untouched =
        phase_ == SleepPhase::Idle || phase_ == SleepPhase::Running;
    phase_ = untouched ? SleepPhase::Idle : SleepPhase::Resuming;
}

// uses-cert: stamp GOLD 2084-30ED-9B69-B396
void SleepRunner::advance(core::Instant<core::ms> now)
{
    const SleepStep step = timer_.tick(now);
    if (std::holds_alternative<EndStep>(step)) {
        finish(now);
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

// uses-cert: stamp GOLD 0EDC-2302-6562-7ADE
void SleepRunner::finish(core::Instant<core::ms> now)
{
    phase_ = SleepPhase::Idle;
    if (!output_.powered()) {
        return;
    }
    // The switch-off mutes first, so the volume goes back unheard.
    end_.sleepEnded(now);
    if (!output_.restore()) {
        ++failures_;
    }
}

// uses-cert: stamp GOLD 0FBF-24B6-3647-01D8
void SleepRunner::rouse()
{
    if (!output_.resume()) {
        ++failures_;
        return;
    }
    phase_ = timer_.active() ? SleepPhase::Running : SleepPhase::Idle;
}

// uses-cert: stamp GOLD 74B5-0811-D185-85C3
void SleepRunner::publish(core::Instant<core::ms> now)
{
    const auto left =
        timer_.remaining(now).value_or(core::Delay<core::ms>{0});
    const auto seconds =
        std::chrono::ceil<std::chrono::seconds>(core::toChrono(left));
    inbox_.publish({phase_, core::fromChrono<core::s>(seconds), failures_,
                    timer_.chosen()});
}

}  // namespace svc
