// uses-cert: stamp-file NONE 5649-6B0C-9E35-CCB2
/// @file
/// Host tests of the question "does this reason hold the sound now": one
/// reason is seen also behind another that is told first.

#include <gtest/gtest.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <thread>

#include "dsp/sound_hold.hpp"

namespace {

using dsp::HoldReason;

/// Every reason, in the order they are told.
constexpr std::array kReasons{
    HoldReason::Stopping, HoldReason::SleepFade, HoldReason::DspDownload,
    HoldReason::Ota, HoldReason::Restart, HoldReason::Standby};

/// How many reasons of the list the hold says are in force.
// uses-cert: stamp GOLD 9F74-C8E3-FBE4-1F79
int inForce(const dsp::SoundHold& hold)
{
    int count = 0;
    for (const HoldReason reason : kReasons) {
        count += hold.holds(reason) ? 1 : 0;
    }
    return count;
}

}  // namespace

// uses-cert: stamp GOLD 5421-508A-2A80-0400
TEST(SoundHoldHolds, AFreeSoundIsHeldByNoReason)
{
    const dsp::SoundHold hold;
    EXPECT_EQ(inForce(hold), 0);
}

/// The case of the alarm: the standby behind a sleep fade told first.
// uses-cert: stamp GOLD D936-43F1-E6FF-3E98
TEST(SoundHoldHolds, SeesAReasonBehindOneToldFirst)
{
    dsp::SoundHold hold;
    hold.hold(HoldReason::Standby);
    hold.hold(HoldReason::SleepFade);

    ASSERT_EQ(hold.reason(), HoldReason::SleepFade);
    EXPECT_TRUE(hold.holds(HoldReason::Standby));
    EXPECT_TRUE(hold.holds(HoldReason::SleepFade));
    EXPECT_EQ(inForce(hold), 2);
}

// uses-cert: stamp GOLD DB99-CEC5-BEA5-DAD6
TEST(SoundHoldHolds, AReasonLiftedIsGoneWhileTheOtherStays)
{
    dsp::SoundHold hold;
    hold.hold(HoldReason::Standby);
    hold.hold(HoldReason::SleepFade);
    hold.release(HoldReason::Standby);

    EXPECT_FALSE(hold.holds(HoldReason::Standby));
    EXPECT_TRUE(hold.holds(HoldReason::SleepFade));
}

// uses-cert: stamp GOLD 6268-C486-AD4A-CC72
TEST(SoundHoldHolds, EachReasonAnswersOnlyForItself)
{
    for (const HoldReason taken : kReasons) {
        dsp::SoundHold hold;
        hold.hold(taken);
        for (const HoldReason asked : kReasons) {
            EXPECT_EQ(hold.holds(asked), asked == taken);
        }
    }
}

/// The question changes nothing: what is told first stays as it was.
// uses-cert: stamp GOLD 2E04-30CE-F13F-A542
TEST(SoundHoldHolds, AskingChangesNothing)
{
    dsp::SoundHold hold;
    hold.hold(HoldReason::Ota);
    static_cast<void>(hold.holds(HoldReason::Ota));
    static_cast<void>(hold.holds(HoldReason::Standby));

    EXPECT_EQ(hold.reason(), HoldReason::Ota);
    EXPECT_EQ(inForce(hold), 1);
}

/// Another task may ask while one takes and lifts another reason: the
/// reason that stays is always seen.
// uses-cert: stamp NONE 00BE-6FEA-EC74-C1A9
TEST(SoundHoldHolds, IsAskedWhileAnotherTaskTakesAndLifts)
{
    dsp::SoundHold hold;
    hold.hold(HoldReason::Standby);
    std::atomic<bool> done{false};
    std::atomic<bool> started{false};
    std::thread other([&hold, &done, &started] {
        while (!done.load()) {
            hold.hold(HoldReason::SleepFade);
            hold.release(HoldReason::SleepFade);
            started.store(true);
        }
    });
    while (!started.load()) {
        std::this_thread::yield();
    }
    bool always = true;
    for (std::size_t round = 0; round < kReasons.size() * kReasons.size();
         ++round) {
        always = always && hold.holds(HoldReason::Standby);
    }
    done.store(true);
    other.join();

    EXPECT_TRUE(always);
}
