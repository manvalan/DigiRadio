// uses-cert: stamp-file GOLD D7CE-FDAF-20EC-EC10
/// @file
/// The state machine of the sleep.

#include "svc/sleep_runner.hpp"

#include <chrono>

namespace svc {

// uses-cert: stamp GOLD 3EED-4E50-94C4-4954
SleepRunner::SleepRunner(ISleepInbox& inbox, SleepOutput& output,
                         ISleepEnd& end, ISoundHold& fading) noexcept
    : inbox_(inbox), output_(output), end_(end), fading_(fading)
{
}

// uses-cert: stamp GOLD 4BC9-43CA-6DCF-726C
void SleepRunner::tick(core::Instant<core::ms> now)
{
    if (const auto asked = inbox_.take()) {
        accept(*asked, now);
    }
    advance(now);
    if (phase_ == SleepPhase::Resuming) {
        rouse();
    }
    if (phase_ != SleepPhase::Fading) {
        fading_.release();
    }
    publish(now);
}

// uses-cert: stamp GOLD 2D35-84D9-E96B-663E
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

// uses-cert: stamp GOLD 0758-4131-326C-8383
void SleepRunner::start(SleepMinutes length, core::Instant<core::ms> now)
{
    timer_.start(length, now);
    const bool untouched =
        phase_ == SleepPhase::Idle || phase_ == SleepPhase::Running;
    phase_ = untouched ? SleepPhase::Running : SleepPhase::Resuming;
}

// uses-cert: stamp GOLD E569-7A9D-2D65-EBC5
void SleepRunner::cancel()
{
    timer_.cancel();
    const bool untouched =
        phase_ == SleepPhase::Idle || phase_ == SleepPhase::Running;
    phase_ = untouched ? SleepPhase::Idle : SleepPhase::Resuming;
}

// uses-cert: stamp GOLD 24B0-A31B-6D26-18B3
void SleepRunner::stop()
{
    const bool faded =
        phase_ == SleepPhase::Fading || phase_ == SleepPhase::Resuming;
    timer_.cancel();
    phase_ = SleepPhase::Idle;
    if (faded) {
        restoreVolume();
    }
}

// uses-cert: stamp GOLD 9B26-6120-9362-0CDB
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
    fadeTo(fading->progress);
}

// uses-cert: stamp GOLD 9569-0450-A13A-41E3
void SleepRunner::fadeTo(FadeProgress progress)
{
    phase_ = SleepPhase::Fading;
    fading_.hold();
    if (!output_.fade(progress)) {
        ++failures_;
    }
}

// uses-cert: stamp GOLD 9792-4BC1-CB5A-C30B
void SleepRunner::finish(core::Instant<core::ms> now)
{
    phase_ = SleepPhase::Idle;
    if (!output_.powered()) {
        return;
    }
    // The switch-off mutes first, so the volume goes back unheard.
    end_.sleepEnded(now);
    restoreVolume();
}

// uses-cert: stamp GOLD BFBD-0A7F-DE2F-CE83
void SleepRunner::restoreVolume()
{
    fading_.release();
    if (!output_.restore()) {
        ++failures_;
        phase_ = SleepPhase::Resuming;
    }
}

// uses-cert: stamp GOLD 3109-556D-D48F-F965
void SleepRunner::rouse()
{
    fading_.release();
    if (!output_.resume()) {
        ++failures_;
        return;
    }
    phase_ = timer_.active() ? SleepPhase::Running : SleepPhase::Idle;
}

// uses-cert: stamp GOLD C13B-5B06-EAB4-A4EE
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
