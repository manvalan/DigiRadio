// uses-cert: stamp-file GOLD AC3C-13E8-2DA1-D94C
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

/// A second task that takes and lifts the sleep fade until it is destroyed.
/// It is built only once that task has made a first round.
// uses-cert: stamp GOLD E9BB-C44F-75B1-74D6
class OtherTask {
public:
    /// The hold must outlive this.
    // uses-cert: stamp GOLD 759A-B4F6-3BF4-977A
    explicit OtherTask(dsp::SoundHold& hold)
        : task_([this, &hold] { run(hold); })
    {
        while (!started_.load()) {
            std::this_thread::yield();
        }
    }

    /// Stops the task and waits for it.
    // uses-cert: stamp GOLD DE45-E59C-CFE9-2F39
    ~OtherTask()
    {
        done_.store(true);
        task_.join();
    }

    OtherTask(const OtherTask&) = delete;
    OtherTask& operator=(const OtherTask&) = delete;

private:
    /// Takes and lifts until told to stop.
    // uses-cert: stamp GOLD 80F1-7498-576C-E55C
    void run(dsp::SoundHold& hold)
    {
        while (!done_.load()) {
            hold.hold(HoldReason::SleepFade);
            hold.release(HoldReason::SleepFade);
            started_.store(true);
        }
    }

    std::atomic<bool> done_{false};
    std::atomic<bool> started_{false};
    std::thread task_;
};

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
// uses-cert: stamp GOLD E926-086E-D3CF-1C13
TEST(SoundHoldHolds, IsAskedWhileAnotherTaskTakesAndLifts)
{
    dsp::SoundHold hold;
    hold.hold(HoldReason::Standby);
    bool always = true;
    {
        const OtherTask busy{hold};
        for (std::size_t round = 0;
             round < kReasons.size() * kReasons.size(); ++round) {
            always = always && hold.holds(HoldReason::Standby);
        }
    }

    EXPECT_TRUE(always);
}
