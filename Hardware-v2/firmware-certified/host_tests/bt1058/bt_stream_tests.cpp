// uses-cert: stamp-file GOLD 05C9-0F23-4F66-D151
/// @file
/// The stream as the BT1058 tells it by itself: format and early streaming.

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "boot/bt_health_section.hpp"
#include "bt1058/a2dp_tracker.hpp"
#include "bt1058/bt_constants.hpp"
#include "bt_service_rig.hpp"
#include "bt_test_constants.hpp"
#include "composition/bt_check.hpp"

namespace {

using boot::BtEarlyStream;
using bt1058::A2dpCodec;
using bt1058::BtStreamFormat;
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

// uses-cert: stamp GOLD 5259-9BD4-C5A9-C535
TEST(BtStreamTest, AnUnknownValueIsNeverGuessed)
{
    bt1058::A2dpTracker tracker;
    for (const char* line : {"+A2DPENC=0", "+A2DPSR=x", "+I2SSR=0"}) {
        feed(tracker, line);
    }
    EXPECT_FALSE(tracker.format().codec.has_value());
    EXPECT_FALSE(tracker.format().a2dp.has_value());
    EXPECT_FALSE(tracker.format().i2s.has_value());
    EXPECT_EQ(tracker.stream().discarded, bt1058_test::kThreeLines);
}

/// A line with a value not valid is dropped: the last valid value stays.
// uses-cert: stamp GOLD 0A5B-D960-F844-9CC0
TEST(BtStreamTest, AnInvalidLineKeepsTheLastValidValue)
{
    const auto table = std::to_array<std::pair<const char*, const char*>>(
        {{"+I2SSR=48000", "+I2SSR=4294967295"},
         {"+A2DPSR=44100", "+A2DPSR=fast"},
         {"+A2DPENC=2", "+A2DPENC=3"}});
    for (const auto& [valid, invalid] : table) {
        bt1058::A2dpTracker tracker;
        feed(tracker, valid);
        const BtStreamFormat before = tracker.format();
        feed(tracker, invalid);
        EXPECT_EQ(tracker.format().i2s, before.i2s) << invalid;
        EXPECT_EQ(tracker.format().a2dp, before.a2dp) << invalid;
        EXPECT_EQ(tracker.format().codec, before.codec) << invalid;
        EXPECT_EQ(tracker.stream().discarded, 1) << invalid;
    }
}

/// Valid lines and lines of other matters are not counted.
// uses-cert: stamp GOLD EF5B-9B04-CF4C-E4BF
TEST(BtStreamTest, OnlyInvalidLinesOfTheFormatAreCounted)
{
    bt1058::A2dpTracker tracker;
    for (const char* line : {"+I2SSR=48000", "+A2DPSR=44100", "+A2DPENC=1",
                             "+A2DPSTAT=4", "+PROFILE=x", "OK", "ERROR"}) {
        feed(tracker, line);
    }
    EXPECT_EQ(tracker.stream().discarded, 0);
}

/// The count stops at its maximum.
// uses-cert: stamp GOLD 1F7F-EE4F-75D5-9FE1
TEST(BtStreamTest, TheCountOfDroppedLinesStopsAtItsMaximum)
{
    bt1058::A2dpTracker tracker;
    for (std::uint32_t line = 0; line <= bt1058::kBtDiscardedLinesMax;
         ++line) {
        feed(tracker, "+I2SSR=x");
    }
    feed(tracker, "+I2SSR=x");
    EXPECT_EQ(tracker.stream().discarded, bt1058::kBtDiscardedLinesMax);
}

/// A rate that fits the parser but not the Rep of SampleRate is unknown.
// uses-cert: stamp GOLD E266-04EE-6BF6-E42C
TEST(BtStreamTest, ARateAboveTheRepIsUnknown)
{
    bt1058::A2dpTracker tracker;
    feed(tracker, "+I2SSR=4294967295");
    EXPECT_FALSE(tracker.format().i2s.has_value());
    EXPECT_EQ(tracker.stream().discarded, 1);
}

// uses-cert: stamp GOLD 331C-FF84-486B-282B
TEST(BtStreamTest, ForgetModuleForgetsTheStream)
{
    bt1058::A2dpTracker tracker;
    for (const char* line :
         {"+I2SSR=48000", "+A2DPSR=44100", "+A2DPENC=1", "+A2DPSTAT=5",
          "+A2DPENC=3"}) {
        feed(tracker, line);
    }
    tracker.forgetModule();
    EXPECT_FALSE(tracker.format().i2s.has_value());
    EXPECT_FALSE(tracker.format().a2dp.has_value());
    EXPECT_FALSE(tracker.format().codec.has_value());
    EXPECT_EQ(tracker.stream().early, BtEarlyStream::Unseen);
    EXPECT_EQ(tracker.stream().discarded, 0);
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
// uses-cert: stamp GOLD F531-DEAD-BD1C-86EA
TEST_F(BtStreamServiceTest, ACodecPastTheLastKnownOneIsNull)
{
    static_cast<void>(writtenWhenTold("+I2SSR=48000\r\n+A2DPENC=3\r\n"));
    EXPECT_EQ(board_.cell.stream().format.i2s, SampleRate{kRate48k});
    EXPECT_FALSE(board_.cell.stream().format.codec.has_value());
    const boot::BtHealthSection section{board_.cell, listening_};
    const auto value = section.renderValue();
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

/// A clock that stands still.
// uses-cert: stamp GOLD E394-1901-838B-5521
class StillClock final : public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD F5CB-7C18-B77D-C53B
    core::Instant<core::ms> now() const override
    {
        return core::Instant<core::ms>{core::Delay<core::ms>{1}};
    }
};

/// With the DSP never ready the module is never reconciled: the rate it
/// tells, right or wrong, fails nothing.
// uses-cert: stamp GOLD 6187-496B-1A57-6330
TEST_F(BtStreamServiceTest, TheRateFailsNothingWhileTheDspIsNeverReady)
{
    dsp_.clock = DspClock::Absent;
    const StillClock clock;
    const composition::BtCheck check{board_.cell, clock};
    static_cast<void>(writtenWhenTold("+A2DPSR=44100\r\n+I2SSR=44100\r\n"));
    const diag::Reading reading = check.read();
    EXPECT_EQ(board_.cell.stream().format.i2s, SampleRate{kRate44k});
    EXPECT_EQ(reading.outcome, diag::Outcome::NotRun);
    EXPECT_EQ(std::string_view(reading.detail.data()), "waiting_dsp");
}

/// Once reconciled, a rate still other than the one of the DSP fails.
// uses-cert: stamp GOLD 4892-B321-88C9-F92C
TEST_F(BtStreamServiceTest, AReconciledModuleAtAnotherRateFails)
{
    const StillClock clock;
    const composition::BtCheck check{board_.cell, clock};
    static_cast<void>(writtenWhenTold("+I2SSR=44100\r\n"));
    const diag::Reading reading = check.read();
    EXPECT_EQ(status(), boot::BtStatus::Ready);
    EXPECT_EQ(reading.outcome, diag::Outcome::Failed);
    EXPECT_EQ(std::string_view(reading.detail.data()), "i2s_rate_mismatch");
}

/// Fixture: a module with a wrong role, so its settings are written and it
/// is restarted with AT+REBOOT.
// uses-cert: stamp GOLD B494-A859-2590-8FB4
class BtStreamRebootTest : public BtStreamServiceTest {
protected:
    /// Runs up to Ready through the restart; `told` comes with the banner.
    // uses-cert: stamp GOLD 8C76-BCD2-8380-2235
    void reconcileWhenTold(std::string_view told)
    {
        reachWaiting();
        board_.log.incoming = "+VER=1\r\n";
        board_.log.incoming += told;
        converse(model_, kManySteps);
    }

    bt1058_test::ModuleModel model_{bt1058_test::wrongSettings()};
};

/// A rate told before AT+REBOOT says nothing of the restarted module.
// uses-cert: stamp GOLD 3D54-8056-F422-0470
TEST_F(BtStreamRebootTest, TheFormatToldBeforeTheRebootIsForgotten)
{
    const StillClock clock;
    const composition::BtCheck check{board_.cell, clock};
    reconcileWhenTold("+I2SSR=44100\r\n+A2DPSR=44100\r\n+A2DPENC=1\r\n");
    ASSERT_EQ(count("AT+REBOOT\r\n"), 1);
    ASSERT_EQ(status(), boot::BtStatus::Ready);
    const BtStreamFormat format = board_.cell.stream().format;
    EXPECT_FALSE(format.i2s.has_value());
    EXPECT_FALSE(format.a2dp.has_value());
    EXPECT_FALSE(format.codec.has_value());
    EXPECT_NE(check.read().outcome, diag::Outcome::Failed);
    const boot::BtHealthSection section{board_.cell, listening_};
    const auto value = section.renderValue();
    ASSERT_TRUE(value.has_value());
    EXPECT_NE(value->text().find(R"("i2s_rate_hz":null)"),
              std::string_view::npos);
}

/// A rate the restarted module tells is judged as any other.
// uses-cert: stamp GOLD 3522-8DA5-BBD4-AEEE
TEST_F(BtStreamRebootTest, AnotherRateToldAfterTheRebootFails)
{
    const StillClock clock;
    const composition::BtCheck check{board_.cell, clock};
    reconcileWhenTold("+I2SSR=44100\r\n");
    ASSERT_EQ(status(), boot::BtStatus::Ready);
    board_.log.incoming += "+I2SSR=44100\r\n";
    converse(model_, kSettleSteps);
    const diag::Reading reading = check.read();
    EXPECT_EQ(reading.outcome, diag::Outcome::Failed);
    EXPECT_EQ(std::string_view(reading.detail.data()), "i2s_rate_mismatch");
}

/// The count of the dropped lines goes on across the restart.
// uses-cert: stamp GOLD EB04-5CC0-39C0-561D
TEST_F(BtStreamRebootTest, TheRebootKeepsTheCountOfDroppedLines)
{
    reconcileWhenTold("+I2SSR=x\r\n");
    ASSERT_EQ(count("AT+REBOOT\r\n"), 1);
    EXPECT_EQ(board_.cell.stream().discarded, 1);
}

}  // namespace
