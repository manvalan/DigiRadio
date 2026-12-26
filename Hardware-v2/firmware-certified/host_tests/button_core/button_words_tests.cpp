// uses-cert: stamp-file GOLD B250-3FCF-1276-49E7
/// @file
/// Host tests of the words and of the timing of the button.

#include <gtest/gtest.h>

#include "button/button_constants.hpp"
#include "button/button_words.hpp"

using button::ToggleOutcome;

// The six words of the health card, one per outcome.
// uses-cert: stamp GOLD CAB3-9776-747B-3E4A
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
}

// uses-cert: stamp GOLD 971F-B192-FAC8-84AE
TEST(ButtonWords, OneWordForEachOutcome)
{
    EXPECT_EQ(button::kToggleWords.size(),
              static_cast<std::size_t>(ToggleOutcome::RefusedBattery) + 1);
}
