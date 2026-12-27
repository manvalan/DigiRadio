// uses-cert: stamp-file GOLD 22C0-8B78-17E1-E079
/// @file
/// Host tests of a touch that wakes the radio the app holds in standby,
/// over the real selector, gate and standby record: a fake kinder than the
/// real gate would hide what the touch says.

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <expected>

#include "button/button_words.hpp"
#include "button_rig.hpp"

namespace {

using button::ToggleOutcome;
using button_rig_test::ButtonRig;
using button_rig_test::kBack;
using button_rig_test::kCut;
using listen_test::kSettled;
using svc::SourceError;

/// A radio playing that the app put in standby.
// uses-cert: stamp GOLD F26B-35B9-B7F6-89E5
struct HeldRig : ButtonRig {
    /// Plays, enters the standby of the app and forgets the calls.
    // uses-cert: stamp GOLD A4EC-2A46-456E-D4EA
    void standbyOfTheApp()
    {
        playing();
        ASSERT_TRUE(ledger.enter());
        ASSERT_TRUE(ledger.held());
        forgetCalls();
    }

    /// Makes every unmute answer so, or go through when empty.
    // uses-cert: stamp GOLD C6CC-CDAD-0F2D-D9E6
    void unmuteAnswers(svc_test::Answer answer)
    {
        board.mute_.unmuteAnswer = answer;
    }

    /// How many unmutes the DSP was asked since the calls were forgotten.
    // uses-cert: stamp GOLD D93F-412D-38A1-8B0E
    [[nodiscard]] std::ptrdiff_t unmutesAsked() const
    {
        return std::ranges::count(board.log_, svc_test::Call::Unmute);
    }
};

}  // namespace

/// A sound held by a download keeps the standby: the touch says so, and
/// the next touch, once the hold is gone, wakes the radio.
// uses-cert: stamp GOLD CD14-929A-2607-EC1F
TEST(ButtonWake, AHeldSoundIsSaidAndTheNextTouchTriesAgain)
{
    HeldRig rig;
    rig.standbyOfTheApp();
    rig.unmuteAnswers(std::unexpected{SourceError::HeldDspDownload});

    EXPECT_EQ(rig.toggle.onTap(kCut), ToggleOutcome::RefusedHeld);
    EXPECT_TRUE(rig.ledger.held());

    rig.unmuteAnswers({});
    EXPECT_EQ(rig.toggle.onTap(kBack), ToggleOutcome::Woke);
    EXPECT_FALSE(rig.ledger.held());
    EXPECT_TRUE(rig.audible());
}

/// A driver that fails the unmute is a failure; the reopening stays owed,
/// and the next touch wakes the radio.
// uses-cert: stamp GOLD 5D72-088E-C69C-94A5
TEST(ButtonWake, ABrokenUnmuteFailsAndTheNextTouchWakes)
{
    HeldRig rig;
    rig.standbyOfTheApp();
    rig.unmuteAnswers(std::unexpected{SourceError::UnmuteFailed});

    EXPECT_EQ(rig.toggle.onTap(kCut), ToggleOutcome::Failed);
    EXPECT_TRUE(rig.ledger.held());

    rig.unmuteAnswers({});
    EXPECT_EQ(rig.toggle.onTap(kBack), ToggleOutcome::Woke);
    EXPECT_FALSE(rig.ledger.held());
    EXPECT_TRUE(rig.audible());
}

/// Under a held sound nothing reopens behind the touch: neither the sync
/// nor the loop asks a second unmute.
// uses-cert: stamp GOLD 3098-8B5C-E39D-D5AD
TEST(ButtonWake, AHeldSoundNeverOpensTheOutput)
{
    HeldRig rig;
    rig.standbyOfTheApp();
    rig.unmuteAnswers(std::unexpected{SourceError::HeldDspDownload});
    ASSERT_EQ(rig.toggle.onTap(kCut), ToggleOutcome::RefusedHeld);

    static_cast<void>(rig.selector.sync());
    rig.loop(kBack);

    EXPECT_EQ(rig.unmutesAsked(), 1);
    EXPECT_TRUE(rig.ledger.held());
}

/// A critical battery refuses the wake too, with the word of the analog
/// domain: the standby stays and nothing is unmuted (K2 of A, after the
/// merge of PR 318).
// uses-cert: stamp GOLD B660-8859-E4BE-2113
TEST(ButtonWake, ACriticalBatteryKeepsTheStandbyAndSaysSo)
{
    HeldRig rig;
    rig.standbyOfTheApp();
    rig.domain.battery.note(power::BatteryState::Critical);

    const auto outcome = rig.toggle.onTap(kCut);

    EXPECT_EQ(button::wordOf(outcome), "battery_critical");
    EXPECT_TRUE(rig.ledger.held());
    EXPECT_EQ(rig.unmutesAsked(), 0);
}
