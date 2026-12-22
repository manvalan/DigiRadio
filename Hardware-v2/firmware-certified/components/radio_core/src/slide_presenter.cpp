// uses-cert: stamp-file GOLD 7599-0FED-97FF-2968
/// @file
/// The TriggerTime of the pictures.

#include "radio/slide_presenter.hpp"

namespace radio {

// uses-cert: stamp GOLD BB6C-7CD1-6BAF-6DDF
SlidePresenter::SlidePresenter(SlideShelf& shelf, const IDabTimeSource& time,
                               const core::IMonotonicClock& clock) noexcept
    : shelf_(shelf), time_(time), clock_(clock)
{
}

// uses-cert: stamp GOLD 680B-1C1C-A950-83F1
void SlidePresenter::offer(const SlideDraft& draft)
{
    held_ = draft;
    tick();
}

// uses-cert: stamp GOLD E797-DCD7-0620-E18A
void SlidePresenter::tick()
{
    if (!held_ || isAhead(held_->trigger)) {
        return;
    }
    shelf_.publish(*held_);
    shown_ = held_->name;
    held_.reset();
}

// uses-cert: stamp GOLD 1386-435B-EED3-696A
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

// uses-cert: stamp GOLD 8420-0EF0-CC47-7D40
bool SlidePresenter::knows(const ContentName& name) const noexcept
{
    return shown_ == name || (held_ && held_->name == name);
}

// uses-cert: stamp GOLD 632F-AB7C-0792-8FE2
void SlidePresenter::discardHeld() noexcept
{
    held_.reset();
}

// uses-cert: stamp GOLD D68D-57CA-D9B4-40E2
void SlidePresenter::clear() noexcept
{
    held_.reset();
    shown_.reset();
    shelf_.withdraw();
}

// uses-cert: stamp GOLD 252F-4DEF-90F6-6983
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
