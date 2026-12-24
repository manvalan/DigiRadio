// uses-cert: stamp-file GOLD A7CA-E25C-81E8-5D92
/// @file
/// Shows each picture when its TriggerTime says.
#pragma once

#include <optional>

#include "core/monotonic_clock.hpp"
#include "radio/dab_time_source.hpp"
#include "radio/mot_header.hpp"
#include "radio/slide_shelf.hpp"
#include "radio/slide_types.hpp"
#include "radio/ticker.hpp"

namespace radio {

/// Publishes a whole picture at once, unless its time is ahead and the DAB
/// time is known: then it holds it until that time. This departs from ETSI
/// TS 101 499, which shows no picture without a time or with a past one.
/// Only for the radio task.
// uses-cert: stamp GOLD E81D-BFDE-D5D9-5846
class SlidePresenter final : public ITicker {
public:
    /// The shelf, the time and the clock must outlive the presenter.
    SlidePresenter(SlideShelf& shelf, const IDabTimeSource& time,
                   const core::IMonotonicClock& clock) noexcept;

    /// Takes a whole picture; it replaces the one held.
    void offer(const SlideDraft& draft);

    /// Shows the held picture when its time has come.
    void tick() override;

    /// A new time for the held picture of this name.
    void retime(const ContentName& name, const TriggerTime& trigger);

    /// Whether the picture of this name is on show or held.
    [[nodiscard]] bool knows(const ContentName& name) const noexcept;

    /// Forgets the held picture: its slot is about to be filled again.
    void discardHeld() noexcept;

    /// Takes every picture off show.
    void clear() noexcept;

private:
    /// Whether the time is ahead of the DAB time.
    [[nodiscard]] bool isAhead(const TriggerTime& trigger) const;

    SlideShelf& shelf_;
    const IDabTimeSource& time_;
    const core::IMonotonicClock& clock_;
    std::optional<SlideDraft> held_{};
    std::optional<ContentName> shown_{};
};

}  // namespace radio
