// uses-cert: stamp-file GOLD FACC-8447-C751-E988
/// @file
/// Host tests of the TriggerTime of the pictures.

#include <gtest/gtest.h>

#include "fake_radio_time.hpp"
#include "fake_slide_parts.hpp"
#include "radio/slide_presenter.hpp"
#include "radio/unknown_dab_time.hpp"
#include "slide_buffers.hpp"
#include "slide_groups.hpp"

namespace {

using namespace radio_test;

constexpr core::Delay<core::s> kNow{kNowEpoch};
constexpr core::Delay<core::s> kLater{kNowEpoch + kLaterSeconds};

// uses-cert: stamp GOLD C6ED-7F23-FAA4-AA2B
radio::ContentName nameOf(std::string_view text)
{
    return *radio::ContentName::of(octetsOf(text));
}

/// A presenter over a shelf, with a time the test sets.
// uses-cert: stamp GOLD EC33-E0FF-9371-716E
struct Rig {
    SmallSlots slots;
    radio::SlideShelf shelf{slots.memory()};
    FakeRadioTime clock;
    FakeDabTime time;
    radio::SlidePresenter presenter{shelf, time, clock};

    // uses-cert: stamp GOLD 680C-4338-6B42-7D3F
    void offer(const radio::TriggerTime& trigger)
    {
        const auto slot = shelf.claimDraft();
        radio::SlideDraft draft;
        draft.slot = slot->slot;
        draft.size = core::Size<core::bytes>(kPicture);
        draft.name = nameOf("a");
        draft.trigger = trigger;
        presenter.offer(draft);
    }

    // uses-cert: stamp GOLD ED54-B628-B5AC-A451
    void knowNow() { time.reading = {kNow, clock.now()}; }

    // uses-cert: stamp GOLD AD9D-955C-0C56-CFC8
    bool isShown()
    {
        presenter.tick();
        return shelf.current().has_value();
    }
};

// uses-cert: stamp GOLD CEA5-C75B-24EC-78DD
TEST(SlidePresenter, ShowsAtOnceWithoutATimeAhead)
{
    for (const radio::TriggerTime& trigger :
         {radio::TriggerTime{radio::TriggerNow{}},
          radio::TriggerTime{radio::TriggerAbsent{}},
          radio::TriggerTime{kNow}}) {
        Rig rig;
        rig.knowNow();
        rig.offer(trigger);
        EXPECT_TRUE(rig.shelf.current());
    }
}

// uses-cert: stamp GOLD 06A8-3950-AA61-7499
TEST(SlidePresenter, ShowsAtOnceWhenTheTimeIsUnknown)
{
    Rig rig;
    rig.offer(kLater);
    EXPECT_TRUE(rig.shelf.current());
    const radio::UnknownDabTime unknown;
    EXPECT_FALSE(unknown.latestTime());
}

// uses-cert: stamp GOLD 29D6-4406-AF11-C199
TEST(SlidePresenter, HoldsAPictureUntilItsTime)
{
    Rig rig;
    rig.knowNow();
    rig.offer(kLater);
    EXPECT_TRUE(rig.presenter.knows(nameOf("a")));
    rig.clock.waitMs(kAlmostMs);
    EXPECT_FALSE(rig.isShown());
    rig.clock.waitMs(1);
    EXPECT_TRUE(rig.isShown());
}

// uses-cert: stamp GOLD 23BC-25BA-9A80-8F13
TEST(SlidePresenter, TakesANewTimeForTheHeldPictureOnly)
{
    Rig rig;
    rig.knowNow();
    rig.offer(kLater);
    rig.presenter.retime(nameOf("b"), radio::TriggerNow{});
    rig.presenter.retime(nameOf("a"), radio::TriggerAbsent{});
    EXPECT_FALSE(rig.shelf.current());
    rig.presenter.retime(nameOf("a"), radio::TriggerNow{});
    EXPECT_TRUE(rig.shelf.current());
    EXPECT_TRUE(rig.presenter.knows(nameOf("a")));
}

// uses-cert: stamp GOLD 6778-8F8D-B572-1DED
TEST(SlidePresenter, ClearAndDiscardForget)
{
    Rig rig;
    rig.knowNow();
    rig.offer(kLater);
    rig.presenter.discardHeld();
    EXPECT_FALSE(rig.presenter.knows(nameOf("a")));
    rig.offer(radio::TriggerNow{});
    rig.presenter.clear();
    EXPECT_FALSE(rig.shelf.current());
    EXPECT_FALSE(rig.presenter.knows(nameOf("a")));
}

}  // namespace
