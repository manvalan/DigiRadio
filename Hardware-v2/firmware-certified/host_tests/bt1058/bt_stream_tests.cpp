// uses-cert: stamp-file GOLD AEED-34EF-A2D8-5016
/// @file
/// The stream as the BT1058 tells it by itself: format and early streaming.

#include <gtest/gtest.h>

#include <string>
#include <string_view>
#include <vector>

#include "boot/bt_health_section.hpp"
#include "bt1058/a2dp_tracker.hpp"
#include "bt_service_rig.hpp"
#include "bt_test_constants.hpp"

namespace {

using boot::BtEarlyStream;
using bt1058::A2dpCodec;
using bt1058::DspClock;
using bt1058::SampleRate;
using bt1058_test::kManySteps;
using bt1058_test::kRate44k;
using bt1058_test::kRate48k;
using bt1058_test::kSettleSteps;

/// Takes one line of the module into the tracker.
// uses-cert: stamp GOLD 8B48-F2D8-4644-8054
void feed(bt1058::A2dpTracker& tracker, std::string_view line)
{
    tracker.onEvent(bt1058::parseBtLine(line));
}

// uses-cert: stamp GOLD 9AF6-E23C-3538-79E4
TEST(BtStreamTest, NothingToldIsNothingKnown)
{
    const bt1058::A2dpTracker tracker;
    EXPECT_FALSE(tracker.format().i2s.has_value());
    EXPECT_FALSE(tracker.format().a2dp.has_value());
    EXPECT_FALSE(tracker.format().codec.has_value());
    EXPECT_EQ(tracker.stream().early, BtEarlyStream::Unseen);
}

// uses-cert: stamp GOLD 6AB6-30AB-B09B-16C2
TEST(BtStreamTest, KeepsTheRateOfTheI2sInput)
{
    bt1058::A2dpTracker tracker;
    feed(tracker, "+I2SSR=48000");
    EXPECT_EQ(tracker.format().i2s, SampleRate{kRate48k});
    EXPECT_FALSE(tracker.format().a2dp.has_value());
}

// uses-cert: stamp GOLD 9D6B-25A8-289B-3EAE
TEST(BtStreamTest, KeepsTheRateOfTheA2dpLink)
{
    bt1058::A2dpTracker tracker;
    feed(tracker, "+A2DPSR=44100");
    EXPECT_EQ(tracker.format().a2dp, SampleRate{kRate44k});
    EXPECT_FALSE(tracker.format().i2s.has_value());
}

// uses-cert: stamp GOLD 4775-7B4E-34E6-2DC7
TEST(BtStreamTest, ReadsTheCodecOneAsSbcAndTwoAsAac)
{
    bt1058::A2dpTracker tracker;
    feed(tracker, "+A2DPENC=1");
    EXPECT_EQ(tracker.format().codec, A2dpCodec::Sbc);
    feed(tracker, "+A2DPENC=2");
    EXPECT_EQ(tracker.format().codec, A2dpCodec::Aac);
}

// uses-cert: stamp GOLD 7530-576F-6053-A9B4
TEST(BtStreamTest, AnUnknownValueIsNeverGuessed)
{
    bt1058::A2dpTracker tracker;
    feed(tracker, "+A2DPENC=1");
    feed(tracker, "+A2DPSR=44100");
    feed(tracker, "+I2SSR=48000");
    for (const char* line : {"+A2DPENC=0", "+A2DPSR=x", "+I2SSR=0"}) {
        feed(tracker, line);
    }
    EXPECT_FALSE(tracker.format().codec.has_value());
    EXPECT_FALSE(tracker.format().a2dp.has_value());
    EXPECT_FALSE(tracker.format().i2s.has_value());
}

/// A rate that fits the parser but not the Rep of SampleRate is unknown.
// uses-cert: stamp GOLD 6A76-7BB5-7630-CE31
TEST(BtStreamTest, ARateAboveTheRepIsUnknown)
{
    bt1058::A2dpTracker tracker;
    feed(tracker, "+I2SSR=48000");
    feed(tracker, "+I2SSR=4294967295");
    EXPECT_FALSE(tracker.format().i2s.has_value());
}

// uses-cert: stamp GOLD 45EC-59C7-EFE0-09AE
TEST(BtStreamTest, ForgetModuleForgetsTheStream)
{
    bt1058::A2dpTracker tracker;
    for (const char* line :
         {"+I2SSR=48000", "+A2DPSR=44100", "+A2DPENC=1", "+A2DPSTAT=5"}) {
        feed(tracker, line);
    }
    tracker.forgetModule();
    EXPECT_FALSE(tracker.format().i2s.has_value());
    EXPECT_FALSE(tracker.format().a2dp.has_value());
    EXPECT_FALSE(tracker.format().codec.has_value());
    EXPECT_EQ(tracker.stream().early, BtEarlyStream::Unseen);
}

// uses-cert: stamp GOLD 4F58-8464-EACD-70F2
TEST(BtStreamTest, StreamingWithoutTheClockOfTheDspIsKept)
{
    bt1058::A2dpTracker tracker;
    tracker.seeDspClock(DspClock::Absent);
    feed(tracker, "+A2DPSTAT=5");
    tracker.seeDspClock(DspClock::Running);
    feed(tracker, "+A2DPSTAT=5");
    EXPECT_EQ(tracker.stream().early, BtEarlyStream::Seen);
}

// uses-cert: stamp GOLD CA70-FA67-85F1-CB0D
TEST(BtStreamTest, StreamingWithTheClockOfTheDspIsNotEarly)
{
    bt1058::A2dpTracker tracker;
    tracker.seeDspClock(DspClock::Absent);
    feed(tracker, "+A2DPSTAT=4");
    tracker.seeDspClock(DspClock::Running);
    feed(tracker, "+A2DPSTAT=5");
    EXPECT_EQ(tracker.stream().early, BtEarlyStream::Unseen);
}

/// The lines a module sends by itself about its stream.
constexpr auto kToldFormat = "+I2SSR=48000\r\n+A2DPSR=44100\r\n"
                             "+A2DPENC=1\r\n";

/// Fixture: the service with a module that may tell its format.
// uses-cert: stamp GOLD B8CF-C37A-20C0-DF2E
class BtStreamServiceTest : public bt1058_test::ServiceFixture {
protected:
    /// Every line written over a run in which the module says `told`.
    // uses-cert: stamp GOLD A88A-2291-0708-C9A7
    std::vector<std::string> writtenWhenTold(std::string_view told)
    {
        bt1058_test::ModuleModel model;
        startWith(model, kSettleSteps);
        board_.log.incoming += told;
        converse(model, kManySteps);
        return board_.log.written;
    }
};

// uses-cert: stamp GOLD EE46-4B8B-F9A3-F7BC
TEST_F(BtStreamServiceTest, TheFormatToldAddsNoAtLine)
{
    const std::vector<std::string> told = writtenWhenTold(kToldFormat);
    board_.log.written.clear();
    board_.analog.state = bt1058::AnalogState::Off;
    step();
    board_.analog.state = bt1058::AnalogState::On;
    const std::vector<std::string> silent = writtenWhenTold("");
    EXPECT_FALSE(told.empty());
    EXPECT_EQ(told, silent);
}

// uses-cert: stamp GOLD 2239-11E9-8303-2484
TEST_F(BtStreamServiceTest, TheStreamToldIsPublished)
{
    static_cast<void>(writtenWhenTold(kToldFormat));
    const boot::BtStreamReport stream = board_.cell.stream();
    EXPECT_EQ(stream.format.i2s, SampleRate{kRate48k});
    EXPECT_EQ(stream.format.a2dp, SampleRate{kRate44k});
    EXPECT_EQ(stream.format.codec, A2dpCodec::Sbc);
    EXPECT_EQ(stream.early, BtEarlyStream::Unseen);
}

// uses-cert: stamp GOLD 94BD-CB73-B158-DDCF
TEST_F(BtStreamServiceTest, AStreamBeforeTheDspIsPublished)
{
    dsp_.clock = DspClock::Absent;
    static_cast<void>(writtenWhenTold("+A2DPSTAT=5\r\n"));
    EXPECT_EQ(board_.cell.stream().early, BtEarlyStream::Seen);
}

// uses-cert: stamp GOLD CD2F-B0A4-90C6-34C0
TEST_F(BtStreamServiceTest, ACutSupplyPublishesNothingKnown)
{
    static_cast<void>(writtenWhenTold(kToldFormat));
    board_.analog.state = bt1058::AnalogState::Off;
    step();
    EXPECT_FALSE(board_.cell.stream().format.i2s.has_value());
}

// uses-cert: stamp GOLD A8A0-D74E-5037-C638
TEST_F(BtStreamServiceTest, AStoppedServicePublishesNothingKnown)
{
    static_cast<void>(writtenWhenTold(kToldFormat));
    service_.shutDown();
    EXPECT_FALSE(board_.cell.stream().format.i2s.has_value());
}

/// The number after the last known codec is unknown, in health too.
// uses-cert: stamp GOLD BF84-94F6-77A1-A608
TEST_F(BtStreamServiceTest, ACodecPastTheLastKnownOneIsNull)
{
    static_cast<void>(writtenWhenTold("+I2SSR=48000\r\n+A2DPENC=3\r\n"));
    EXPECT_EQ(board_.cell.stream().format.i2s, SampleRate{kRate48k});
    EXPECT_FALSE(board_.cell.stream().format.codec.has_value());
    const auto value = boot::BtHealthSection{board_.cell}.renderValue();
    ASSERT_TRUE(value.has_value());
    EXPECT_NE(value->text().find(R"("codec":null)"), std::string_view::npos);
}

/// The clock the service sees reaches the stream before the lines do.
// uses-cert: stamp GOLD E6B2-2376-E6DE-5EFE
TEST_F(BtStreamServiceTest, AStreamWithTheDspRunningIsNotEarly)
{
    dsp_.clock = DspClock::Running;
    static_cast<void>(writtenWhenTold("+A2DPSTAT=5\r\n+I2SSR=48000\r\n"));
    EXPECT_EQ(board_.cell.stream().format.i2s, SampleRate{kRate48k});
    EXPECT_EQ(board_.cell.stream().early, BtEarlyStream::Unseen);
}

}  // namespace
