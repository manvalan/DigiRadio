// uses-cert: stamp-file GOLD 136F-A6A8-5E84-6FF6
/// @file
/// Host tests of how long one command waits for its answer.

#include <gtest/gtest.h>

#include <atomic>
#include <latch>
#include <optional>
#include <stop_token>
#include <thread>

#include "dsp_ports/command_call.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"
#include "dsp_ports_test_constants.hpp"
#include "mixer_adapter_test_constants.hpp"
#include "timed.hpp"

namespace {

namespace values = dsp_ports::test;
using Taken = std::optional<dsp::AudioMailbox::Pending>;

/// The first command queued, or none when asked to stop before one comes.
// uses-cert: stamp GOLD 5764-C043-5295-A4AF
Taken takeQueued(const std::stop_token& stop, dsp::AudioMailbox& mailbox)
{
    Taken next = mailbox.takeNext();
    while (!next && !stop.stop_requested()) {
        std::this_thread::yield();
        next = mailbox.takeNext();
    }
    return next;
}

/// What the task does with the command it takes: it is silent past the wait,
/// then puts the state in force or not, and answers.
// uses-cert: stamp GOLD 14BE-6C4D-E99C-065B
struct LateAnswer {
    std::expected<void, dsp::DspError> outcome;
    bool takesEffect;
};

/// Carries out a command answered late, confirmed by a state the task sets.
// uses-cert: stamp GOLD 17EB-098D-EA6A-F858
std::expected<void, dsp::DspError> confirmedLate(const LateAnswer& answer)
{
    dsp::AudioMailbox mailbox;
    std::atomic<bool> inForce{false};
    const std::jthread chip{[&](const std::stop_token& stop) {
        if (const Taken next = takeQueued(stop, mailbox)) {
            std::this_thread::sleep_for(values::kPastReplyWait);
            inForce = answer.takesEffect;
            mailbox.complete(next->ticket, answer.outcome);
        }
    }};
    return dsp_ports::carryOutAndConfirm(mailbox, dsp::Mute{},
        values::kReplyWait,
        {[&inForce] { return inForce.load(); }, values::kConfirmPatience});
}

}  // namespace

/// A volume from the mixer may ramp as long as any volume, and a mute as
/// long as any switch: neither has the short wait of the other commands.
// uses-cert: stamp GOLD D8F9-5259-410E-E1F9
TEST(CommandCall, AMixerCommandWaitsAsLongAsItsWorkTakes)
{
    EXPECT_EQ(dsp_ports::mixerCommandWait(
                  dsp::SetVolumeDb{values::kWantedVolumeDb}),
              dsp_ports::kVolumeTimeout);
    EXPECT_EQ(dsp_ports::mixerCommandWait(dsp::Mute{}),
              dsp_ports::kSwitchCommandTimeout);
    EXPECT_EQ(dsp_ports::mixerCommandWait(dsp::Unmute{}),
              dsp_ports::kSwitchCommandTimeout);
}

// uses-cert: stamp GOLD 116B-F270-BD1A-0CC7
TEST(CommandCall, ALateCommandThatTakesEffectSucceeds)
{
    EXPECT_TRUE(confirmedLate({{}, true}));
}

// uses-cert: stamp GOLD 8396-81F5-DB3A-970D
TEST(CommandCall, ALateCommandThatFailsIsNotASuccess)
{
    std::expected<void, dsp::DspError> done;
    const auto took = values::timed([&done] {
        done = confirmedLate(
            {std::unexpected(dsp::DspError::ReadbackMismatch), false});
    });
    EXPECT_EQ(done, std::unexpected(dsp::DspError::OutcomeUnknown));
    EXPECT_GE(took, values::kReplyWait + values::kConfirmPatience);
}

/// Withdrawn from the queue it never runs, whatever the state says.
// uses-cert: stamp GOLD 2954-BA76-CA19-615A
TEST(CommandCall, ACommandCancelledInTheQueueIsNeverCarriedOut)
{
    dsp::AudioMailbox mailbox;
    const auto done = dsp_ports::carryOutAndConfirm(mailbox, dsp::Mute{},
        values::kReplyWait,
        {[] { return true; }, values::kConfirmPatience});
    EXPECT_EQ(done, std::unexpected(dsp::DspError::Timeout));
    EXPECT_FALSE(mailbox.takeNext());
}

/// A failure the task answered in time is not looked into.
// uses-cert: stamp GOLD 6553-677E-2CD5-9880
TEST(CommandCall, AFailureInsideTheWaitStandsWhateverTheState)
{
    dsp::AudioMailbox mailbox;
    const std::jthread chip{[&mailbox](const std::stop_token& stop) {
        if (const Taken next = takeQueued(stop, mailbox)) {
            mailbox.complete(next->ticket,
                std::unexpected(dsp::DspError::ReadbackMismatch));
        }
    }};
    const auto done = dsp_ports::carryOutAndConfirm(mailbox, dsp::Mute{},
        values::kReplyWait,
        {[] { return true; }, values::kConfirmPatience});
    EXPECT_EQ(done, std::unexpected(dsp::DspError::ReadbackMismatch));
}

/// An answer that comes late, but inside the wait, is the outcome.
// uses-cert: stamp GOLD 5D25-B4D0-8DDF-EE23
TEST(CommandCall, AnAnswerInsideTheWaitSucceeds)
{
    dsp::AudioMailbox mailbox;
    const std::jthread chip{[&mailbox](const std::stop_token& stop) {
        if (const Taken next = takeQueued(stop, mailbox)) {
            std::this_thread::sleep_for(values::kReplyDelay);
            mailbox.complete(next->ticket, {});
        }
    }};
    EXPECT_TRUE(
        dsp_ports::carryOut(mailbox, dsp::Mute{}, values::kReplyWait));
}

/// Never taken: Timeout after the whole wait, and the command is withdrawn.
// uses-cert: stamp GOLD 68F6-F3D6-F627-CE25
TEST(CommandCall, ACommandNeverTakenTimesOutAndIsWithdrawn)
{
    dsp::AudioMailbox mailbox;
    std::expected<void, dsp::DspError> done;
    const auto took = values::timed([&] {
        done = dsp_ports::carryOut(mailbox, dsp::Mute{}, values::kReplyWait);
    });
    EXPECT_EQ(done, std::unexpected(dsp::DspError::Timeout));
    EXPECT_GE(took, values::kReplyWait);
    EXPECT_LT(took, values::kReplyWait + values::kReplySlack);
    EXPECT_FALSE(mailbox.takeNext());
}

/// Taken but answered after the wait: OutcomeUnknown, since it may still
/// take effect, and the late answer is dropped.
// uses-cert: stamp GOLD 2C90-4040-B695-CC62
TEST(CommandCall, AnAnswerAfterTheWaitIsNotTheOutcome)
{
    dsp::AudioMailbox mailbox;
    std::latch gaveUp{1};
    std::jthread chip{[&](const std::stop_token& stop) {
        if (const Taken next = takeQueued(stop, mailbox)) {
            gaveUp.wait();
            mailbox.complete(next->ticket, {});
        }
    }};
    const auto done =
        dsp_ports::carryOut(mailbox, dsp::Mute{}, values::kReplyWait);
    gaveUp.count_down();
    chip.request_stop();
    chip.join();
    EXPECT_EQ(done, std::unexpected(dsp::DspError::OutcomeUnknown));
    EXPECT_FALSE(mailbox.takeNext());
}

/// With no patience the state is not looked at, whatever it holds.
// uses-cert: stamp GOLD 5F30-3AD3-E2E0-9114
TEST(CommandCall, NoPatienceLeavesALateCommandUnconfirmed)
{
    dsp::AudioMailbox mailbox;
    const std::jthread chip{[&mailbox](const std::stop_token& stop) {
        if (const Taken next = takeQueued(stop, mailbox)) {
            std::this_thread::sleep_for(values::kPastReplyWait);
            mailbox.complete(next->ticket, {});
        }
    }};
    const auto done = dsp_ports::carryOutAndConfirm(mailbox, dsp::Mute{},
        values::kReplyWait,
        {[] { return true; }, std::chrono::milliseconds::zero()});
    EXPECT_EQ(done, std::unexpected(dsp::DspError::OutcomeUnknown));
}

/// A declared limit: a later command that changes the curve before ours is
/// seen leaves ours unconfirmed, though it took effect.
// uses-cert: stamp GOLD 0260-FC38-C5B8-BC72
TEST(CommandCall, ACurveReplacedBeforeItIsSeenIsNotConfirmed)
{
    dsp::AudioMailbox mailbox;
    std::atomic<int> curve{0};
    const std::jthread chip{[&](const std::stop_token& stop) {
        if (const Taken next = takeQueued(stop, mailbox)) {
            curve = 1;
            curve = 2;
            std::this_thread::sleep_for(values::kPastReplyWait);
            mailbox.complete(next->ticket, {});
        }
    }};
    const auto done = dsp_ports::carryOutAndConfirm(mailbox, dsp::Mute{},
        values::kReplyWait,
        {[&curve] { return curve.load() == 1; }, values::kConfirmPatience});
    EXPECT_EQ(done, std::unexpected(dsp::DspError::OutcomeUnknown));
}
