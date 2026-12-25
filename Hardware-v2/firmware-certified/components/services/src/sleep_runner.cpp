// uses-cert: stamp-file GOLD AF3E-523D-C95B-CB60
/// @file
/// The state machine of the sleep.

#include "svc/sleep_runner.hpp"

#include <chrono>

namespace svc {

// uses-cert: stamp GOLD 9B81-3759-7A92-4CC3
SleepRunner::SleepRunner(ISleepInbox& inbox, SleepOutput& output,
                         ISleepEnd& end) noexcept
    : inbox_(inbox), output_(output), end_(end)
{
}

// uses-cert: stamp GOLD FFB0-42C8-B0E1-DFA2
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

// uses-cert: stamp GOLD A1AA-5FA1-FD0A-4F1B
void SleepRunner::accept(const SleepRequest& asked,
                         core::Instant<core::ms> now)
{
    if (const auto* const begin = std::get_if<SleepStart>(&asked)) {
        start(begin->minutes, now);
    } else if (std::holds_alternative<SleepCancel>(asked)) {
        cancel();
    } else if (std::holds_alternative<SleepStop>(asked)) {
        stop();
    } else {
        timer_.cancel();
        phase_ = SleepPhase::Idle;
    }
}

// uses-cert: stamp GOLD A9E7-FFE3-1DD2-A972
void SleepRunner::start(SleepMinutes length, core::Instant<core::ms> now)
{
    timer_.start(length, now);
    const bool untouched =
        phase_ == SleepPhase::Idle || phase_ == SleepPhase::Running;
    phase_ = untouched ? SleepPhase::Running : SleepPhase::Resuming;
}

// uses-cert: stamp GOLD 35C6-46E3-5C7F-22BE
void SleepRunner::cancel()
{
    timer_.cancel();
    const bool untouched =
        phase_ == SleepPhase::Idle || phase_ == SleepPhase::Running;
    phase_ = untouched ? SleepPhase::Idle : SleepPhase::Resuming;
}

// uses-cert: stamp GOLD BC0B-016A-758D-E1E5
void SleepRunner::stop()
{
    const bool faded =
        phase_ == SleepPhase::Fading || phase_ == SleepPhase::Resuming;
    timer_.cancel();
    phase_ = SleepPhase::Idle;
    if (faded && !output_.restore()) {
        ++failures_;
    }
}

// uses-cert: stamp GOLD 3F63-840A-3264-0AD7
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

// uses-cert: stamp GOLD DBCD-D36F-7ACD-E158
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

// uses-cert: stamp GOLD A1D3-5E58-9F96-60CC
void SleepRunner::rouse()
{
    if (!output_.resume()) {
        ++failures_;
        return;
    }
    phase_ = timer_.active() ? SleepPhase::Running : SleepPhase::Idle;
}

// uses-cert: stamp GOLD 5596-898A-B67D-6EF8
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
