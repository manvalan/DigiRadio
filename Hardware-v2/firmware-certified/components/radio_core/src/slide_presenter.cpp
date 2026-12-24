// uses-cert: stamp-file GOLD 9711-9591-4B43-F4F1
/// @file
/// The TriggerTime of the pictures.

#include "radio/slide_presenter.hpp"

namespace radio {

// uses-cert: stamp GOLD 9CD2-3927-3AE1-C36A
SlidePresenter::SlidePresenter(SlideShelf& shelf, const IDabTimeSource& time,
                               const core::IMonotonicClock& clock) noexcept
    : shelf_(shelf), time_(time), clock_(clock)
{
}

// uses-cert: stamp GOLD DFD6-2F87-D7FB-D53C
void SlidePresenter::offer(const SlideDraft& draft)
{
    held_ = draft;
    tick();
}

// uses-cert: stamp GOLD C049-4EC4-38F5-1400
void SlidePresenter::tick()
{
    if (!held_ || isAhead(held_->trigger)) {
        return;
    }
    shelf_.publish(*held_);
    shown_ = held_->name;
    held_.reset();
}

// uses-cert: stamp GOLD 4458-4232-326C-7C23
void SlidePresenter::retime(const ContentName& name,
                            const TriggerTime& trigger)
{
    // A repetition without a time says nothing new.
    if (!held_ || held_->name != name ||
        std::holds_alternative<TriggerAbsent>(trigger)) {
        return;
    }
    held_->trigger = trigger;
    tick();
}

// uses-cert: stamp GOLD CBE4-4D47-7BFB-58E6
bool SlidePresenter::knows(const ContentName& name) const noexcept
{
    return shown_ == name || (held_ && held_->name == name);
}

// uses-cert: stamp GOLD 18A9-AAC7-1F87-F7CC
void SlidePresenter::discardHeld() noexcept
{
    held_.reset();
}

// uses-cert: stamp GOLD 535D-6A4B-579F-92CA
void SlidePresenter::clear() noexcept
{
    held_.reset();
    shown_.reset();
    shelf_.withdraw();
}

// uses-cert: stamp GOLD AF22-AF1E-2E4E-40F5
bool SlidePresenter::isAhead(const TriggerTime& trigger) const
{
    const auto* at = std::get_if<core::Delay<core::s>>(&trigger);
    if (at == nullptr) {
        return false;
    }
    const auto reading = time_.latestTime();
    if (!reading) {
        return false;
    }
    const auto since = core::truncateTo<core::s>(clock_.now() -
                                                 reading->readAt);
    return reading->sinceUnixEpoch + since < *at;
}

}  // namespace radio
