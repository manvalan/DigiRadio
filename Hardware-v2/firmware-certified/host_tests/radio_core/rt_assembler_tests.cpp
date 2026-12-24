// uses-cert: stamp-file GOLD 4061-BB50-9DC5-91AA
/// @file
/// Host tests of the RadioText.

#include <gtest/gtest.h>

#include <string>

#include "radio/rt_assembler.hpp"
#include "rds_station.hpp"

namespace {

using radio_test::feedRt;
using radio_test::RtFlag;

/// The published text, or "-".
// uses-cert: stamp GOLD D875-3E03-ACCF-A8AE
std::string shown(const radio::RtAssembler& rt)
{
    const auto text = rt.text();
    return text ? std::string(text->view()) : std::string("-");
}

/// Sixteen segments of four: a text with no end marker.
// uses-cert: stamp GOLD 9D48-0702-DF00-D7E7
std::string fullText()
{
    std::string text;
    for (std::size_t i = 0; i < radio::kRtCharacters; ++i) {
        text.push_back(static_cast<char>('a' + (i & 2)));
    }
    return text;
}

}  // namespace

/// The text is complete at its end marker.
// uses-cert: stamp GOLD BAD6-A6A7-093D-93C4
TEST(RtAssembler, CompleteAtTheEndMarker)
{
    radio::RtAssembler rt;
    rt.apply(radio_test::rtGroup("Test\r   ", 0));
    EXPECT_EQ(shown(rt), "-");
    rt.apply(radio_test::rtGroup("Test\r   ", 1));
    EXPECT_EQ(shown(rt), "Test");
    EXPECT_EQ(rt.raw().size(), std::string_view("Test").size());
}

/// Without a marker all sixteen segments are needed.
// uses-cert: stamp GOLD A683-ACBF-5FD1-D845
TEST(RtAssembler, SixtyFourCharacters)
{
    radio::RtAssembler rt;
    const std::string text = fullText();
    feedRt(rt, text);
    EXPECT_EQ(shown(rt), text);
}

/// A segment missing before the marker leaves nothing.
// uses-cert: stamp GOLD 030B-7B70-1D80-8331
TEST(RtAssembler, GapIsNotPublished)
{
    radio::RtAssembler rt;
    rt.apply(radio_test::rtGroup("abcdefg\r", 1));
    EXPECT_EQ(shown(rt), "-");
    rt.apply(radio_test::rtGroup("abcdefg\r", 0));
    EXPECT_EQ(shown(rt), "abcdefg");
}

/// 2B carries two characters per segment in block D.
// uses-cert: stamp GOLD DF99-3DB7-A0F0-D281
TEST(RtAssembler, VersionB)
{
    radio::RtAssembler rt;
    rt.apply(radio_test::rtGroupB("Hi\r ", 0));
    rt.apply(radio_test::rtGroupB("Hi\r ", 1));
    EXPECT_EQ(shown(rt), "Hi");
}

/// A change of the A/B flag clears the text at once.
// uses-cert: stamp GOLD 5867-7416-E646-D559
TEST(RtAssembler, FlagChangeClears)
{
    radio::RtAssembler rt;
    feedRt(rt, "Old\r");
    const auto change =
        rt.apply(radio_test::rtGroup("New text\r   ", 0, RtFlag::Second));
    EXPECT_EQ(change, radio::RtChange::Restarted);
    EXPECT_EQ(shown(rt), "-");
    EXPECT_TRUE(rt.raw().empty());
    feedRt(rt, "New text\r   ", RtFlag::Second);
    EXPECT_EQ(shown(rt), "New text");
}

/// The first group restarts nothing.
// uses-cert: stamp GOLD 98FF-B839-FC4F-61D2
TEST(RtAssembler, FirstGroupIsNoRestart)
{
    radio::RtAssembler rt;
    EXPECT_EQ(rt.apply(radio_test::rtGroup("Old\r", 0)),
              radio::RtChange::None);
}

/// A corrected segment counts when it arrives twice alike.
// uses-cert: stamp GOLD 2B78-BEBC-5E7B-E642
TEST(RtAssembler, CorrectedNeedsASecondRead)
{
    radio::RtAssembler rt;
    feedRt(rt, "Same\r   ", RtFlag::First, radio_test::kBleAllCorrected);
    EXPECT_EQ(shown(rt), "-");
    feedRt(rt, "Sane\r   ", RtFlag::First, radio_test::kBleAllCorrected);
    EXPECT_EQ(shown(rt), "-");
    feedRt(rt, "Sane\r   ", RtFlag::First, radio_test::kBleAllCorrected);
    EXPECT_EQ(shown(rt), "Sane");
}

/// Badly corrected and lost blocks carry no text.
// uses-cert: stamp GOLD 01BB-F007-3337-53A2
TEST(RtAssembler, RejectedIsIgnored)
{
    radio::RtAssembler rt;
    feedRt(rt, "Bad\r", RtFlag::First, radio_test::kBleDHeavy);
    feedRt(rt, "Bad\r", RtFlag::First, radio_test::kBleBLost);
    EXPECT_EQ(shown(rt), "-");
}

/// reset() forgets the text and the flag.
// uses-cert: stamp GOLD 1976-42FD-0FEB-2A83
TEST(RtAssembler, ResetForgets)
{
    radio::RtAssembler rt;
    feedRt(rt, "Old\r");
    rt.reset();
    EXPECT_EQ(shown(rt), "-");
    EXPECT_TRUE(rt.raw().empty());
}
