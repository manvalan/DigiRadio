// uses-cert: stamp-file GOLD 8999-AF32-0553-F142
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

// uses-cert: stamp GOLD 4A22-1286-FB90-3103
radio::ContentName nameOf(std::string_view text)
{
    return *radio::ContentName::of(octetsOf(text));
}

/// A presenter over a shelf, with a time the test sets.
// uses-cert: stamp GOLD B86D-80E0-25C9-C2EB
struct Rig {
    SmallSlots slots;
    radio::SlideShelf shelf{slots.memory()};
    FakeRadioTime clock;
    FakeDabTime time;
    radio::SlidePresenter presenter{shelf, time, clock};

    // uses-cert: stamp GOLD F0FB-BC6B-9693-5DC6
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

    // uses-cert: stamp GOLD 48AA-580C-3B2E-6377
    void knowNow() { time.reading = {kNow, clock.now()}; }

    // uses-cert: stamp GOLD C756-123B-F19B-5E36
    bool isShown()
    {
        presenter.tick();
        return shelf.current().has_value();
    }
};

// uses-cert: stamp GOLD 8844-0A8D-2592-2A6A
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

// uses-cert: stamp GOLD 6D74-A72A-4A8E-1FD8
TEST(SlidePresenter, ShowsAtOnceWhenTheTimeIsUnknown)
{
    Rig rig;
    rig.offer(kLater);
    EXPECT_TRUE(rig.shelf.current());
    const radio::UnknownDabTime unknown;
    EXPECT_FALSE(unknown.latestTime());
}

// uses-cert: stamp GOLD 899C-F652-C4DF-1966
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

// uses-cert: stamp GOLD 0424-4640-5FA3-6D36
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

// uses-cert: stamp GOLD 3724-2A92-6EC8-6FAC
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
