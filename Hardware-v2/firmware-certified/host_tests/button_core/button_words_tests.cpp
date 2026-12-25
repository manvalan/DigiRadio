// uses-cert: stamp-file GOLD 486B-B619-F89C-3C3E
/// @file
/// Host tests of the words and of the timing of the button.

#include <gtest/gtest.h>

#include "button/button_constants.hpp"
#include "button/button_words.hpp"

using button::ToggleOutcome;

// The six words of the health card, one per outcome.
// uses-cert: stamp GOLD 0660-69AD-98C0-52A0
TEST(ButtonWords, EveryOutcomeHasItsWord)
{
    EXPECT_EQ(button::wordOf(ToggleOutcome::None), "none");
    EXPECT_EQ(button::wordOf(ToggleOutcome::TurnedOff), "turned_off");
    EXPECT_EQ(button::wordOf(ToggleOutcome::TurnedOn), "turned_on");
    EXPECT_EQ(button::wordOf(ToggleOutcome::RefusedOta), "ota");
    EXPECT_EQ(button::wordOf(ToggleOutcome::RefusedRestart),
              "restart_pending");
    EXPECT_EQ(button::wordOf(ToggleOutcome::Failed), "failed");
}

// uses-cert: stamp GOLD B9AD-97D8-F947-6673
TEST(ButtonWords, OneWordForEachOutcome)
{
    EXPECT_EQ(button::kToggleWords.size(),
              static_cast<std::size_t>(ToggleOutcome::Failed) + 1);
}
