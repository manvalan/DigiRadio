// uses-cert: stamp-file GOLD E02E-EE0C-0807-B84D
/// @file
/// The state machine of the sleep.

#include "svc/sleep_runner.hpp"

#include <chrono>

namespace svc {

// uses-cert: stamp GOLD EAE6-9E05-2526-A160
SleepRunner::SleepRunner(ISleepInbox& inbox, SleepOutput& output,
                         ISleepEnd& end) noexcept
    : inbox_(inbox), output_(output), end_(end)
{
}

// uses-cert: stamp GOLD 3B5E-1831-9AAC-E1B4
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

// uses-cert: stamp GOLD 2F17-CA0C-BF3A-E042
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

// uses-cert: stamp GOLD D868-6539-0739-0697
void SleepRunner::start(SleepMinutes length, core::Instant<core::ms> now)
{
    timer_.start(length, now);
    const bool untouched =
        phase_ == SleepPhase::Idle || phase_ == SleepPhase::Running;
    phase_ = untouched ? SleepPhase::Running : SleepPhase::Resuming;
}

// uses-cert: stamp GOLD AA65-1371-D794-1FB9
void SleepRunner::cancel()
{
    timer_.cancel();
    const bool untouched =
        phase_ == SleepPhase::Idle || phase_ == SleepPhase::Running;
    phase_ = untouched ? SleepPhase::Idle : SleepPhase::Resuming;
}

// uses-cert: stamp GOLD FAE7-BE25-C725-9214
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

// uses-cert: stamp GOLD BA2F-0FB7-76B7-11E1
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

// uses-cert: stamp GOLD 6D19-58AD-41D1-F8F9
void SleepRunner::rouse()
{
    if (!output_.resume()) {
        ++failures_;
        return;
    }
    phase_ = timer_.active() ? SleepPhase::Running : SleepPhase::Idle;
}

// uses-cert: stamp GOLD 6517-512E-1712-9211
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
