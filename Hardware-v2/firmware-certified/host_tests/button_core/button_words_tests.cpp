// uses-cert: stamp-file GOLD 0297-D7C5-1767-253E
/// @file
/// Host tests of the words and of the timing of the button.

#include <gtest/gtest.h>

#include "button/button_constants.hpp"
#include "button/button_words.hpp"

using button::ToggleOutcome;

// The nine words of the health card, one per outcome.
// uses-cert: stamp GOLD 6823-04B7-A705-7175
TEST(ButtonWords, EveryOutcomeHasItsWord)
{
    EXPECT_EQ(button::wordOf(ToggleOutcome::None), "none");
    EXPECT_EQ(button::wordOf(ToggleOutcome::TurnedOff), "turned_off");
    EXPECT_EQ(button::wordOf(ToggleOutcome::TurnedOn), "turned_on");
    EXPECT_EQ(button::wordOf(ToggleOutcome::RefusedOta), "ota");
    EXPECT_EQ(button::wordOf(ToggleOutcome::RefusedRestart),
              "restart_pending");
    EXPECT_EQ(button::wordOf(ToggleOutcome::Failed), "failed");
    EXPECT_EQ(button::wordOf(ToggleOutcome::RefusedBattery),
              "battery_critical");
    EXPECT_EQ(button::wordOf(ToggleOutcome::Woke), "woke");
    EXPECT_EQ(button::wordOf(ToggleOutcome::RefusedHeld), "sound_held");
}

// uses-cert: stamp GOLD 5090-6E62-986D-6C10
TEST(ButtonWords, OneWordForEachOutcome)
{
    EXPECT_EQ(button::kToggleWords.size(),
              static_cast<std::size_t>(ToggleOutcome::RefusedHeld) + 1);
}
