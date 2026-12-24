// uses-cert: stamp-file GOLD 26FC-33C4-FDF2-D471
/// @file
/// Host tests of the control box of following.

#include <gtest/gtest.h>

#include <thread>

#include "af_test_constants.hpp"
#include "fake_af_store.hpp"
#include "radio/af_control_box.hpp"

namespace {

using namespace radio_test;
namespace follow = radio::follow;

// uses-cert: stamp GOLD 20E3-0CD8-DEF0-F39C
radio::FmFrequency fm(core::Frequency<core::kHz> khz)
{
    return radio::FmFrequency::make(khz).value();
}

// uses-cert: stamp GOLD 2072-75DB-BE3E-C66E
radio::AfChange enabled()
{
    return {radio::AfFollow::Enabled,
            radio::DabReturnInterval::make(kChosenMinutes).value()};
}

// uses-cert: stamp GOLD 4FFA-215C-3562-493E
TEST(AfControlBox, StartsDisabledAndKeepsWhatWasStored)
{
    FakeAfStore store;
    EXPECT_EQ(radio::AfControlBox{store}.settings(), radio::AfSettingsNow{});
    ASSERT_TRUE(radio::AfControlBox{store}.apply(enabled()));
    const radio::AfControlBox reborn{store};
    EXPECT_EQ(reborn.settings().follow, radio::AfFollow::Enabled);
    EXPECT_EQ(reborn.settings().back.minutes(), kChosenMinutes);
}

// uses-cert: stamp GOLD AE2A-8127-495F-1CDE
TEST(AfControlBox, AnEmptyMemberStaysAndAFailedSaveChangesNothing)
{
    FakeAfStore store;
    radio::AfControlBox box{store};
    ASSERT_TRUE(box.apply(enabled()));
    ASSERT_TRUE(box.apply({radio::AfFollow::Disabled, std::nullopt}));
    EXPECT_EQ(box.settings().back.minutes(), kChosenMinutes);
    store.broken = true;
    EXPECT_FALSE(box.apply(enabled()));
    EXPECT_EQ(box.settings().follow, radio::AfFollow::Disabled);
}

// uses-cert: stamp GOLD D347-0486-D774-AB4A
TEST(AfControlBox, CountsEveryEvent)
{
    FakeAfStore store;
    radio::AfControlBox box{store};
    box.note(follow::FmHunted{});
    box.note(follow::FmSwitched{{fm(kHopFrom), fm(kHopTo)}});
    box.note(follow::DabHunted{});
    box.note(follow::DabSwitched{});
    box.note(follow::FellBack{});
    EXPECT_EQ(box.stats().fallback, radio::FallbackState::OnFmFallback);
    box.note(follow::Returned{});
    const radio::AfStats read = box.stats();
    EXPECT_EQ(read.counters.hunts, 1U);
    EXPECT_EQ(read.counters.switches, 1U);
    EXPECT_EQ(read.counters.dabHunts, 1U);
    EXPECT_EQ(read.counters.dabSwitches, 1U);
    EXPECT_EQ(read.counters.dabReturns, 1U);
    EXPECT_EQ(read.fallback, radio::FallbackState::OnOrigin);
    ASSERT_TRUE(read.last);
    EXPECT_EQ(read.last->to, fm(kHopTo));
    box.note(follow::FellBack{});
    box.note(follow::FallbackEnded{});
    EXPECT_EQ(box.stats().fallback, radio::FallbackState::OnOrigin);
}

/// The radio task counts while the HTTP task reads and writes.
// uses-cert: stamp GOLD 17A4-EC6D-EB8E-19E2
TEST(AfControlBox, SurvivesTwoTasks)
{
    FakeAfStore store;
    radio::AfControlBox box{store};
    std::thread radioTask([&] {
        for (std::size_t each = 0; each < kRaceRounds; ++each) {
            box.note(follow::FmHunted{});
            static_cast<void>(box.settings());
        }
    });
    for (std::size_t each = 0; each < kRaceRounds; ++each) {
        static_cast<void>(box.apply(enabled()));
        static_cast<void>(box.stats());
    }
    radioTask.join();
    EXPECT_EQ(box.stats().counters.hunts, kRaceRounds);
}

}  // namespace
