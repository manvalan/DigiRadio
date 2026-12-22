// uses-cert: stamp-file GOLD 8357-034C-74A9-EBCB
/// @file
/// Host tests of the command queue of the radio task.

#include <variant>

#include <gtest/gtest.h>

#include "fake_radio_signals.hpp"
#include "mailbox_test_constants.hpp"
#include "radio_shell/radio_mailbox.hpp"

namespace {

using radio_api::QueueFailure;
using radio_shell_test::kDeadlineMs;
namespace command = radio::command;

/// A take that does not wait.
constexpr core::Delay<core::ms> kNoWait{0};

constexpr core::Instant<core::ms> kDeadline{
    core::Delay<core::ms>{kDeadlineMs}};

/// The mailbox over the fakes.
// uses-cert: stamp GOLD E919-5532-160A-B79C
struct Rig {
    radio_shell_test::FakeRadioSignals signals;
    radio_shell::RadioMailbox mailbox{signals, signals};

    /// Takes one command and answers it with this outcome.
    // uses-cert: stamp GOLD 3DB3-3490-8F70-34A8
    void serve(const radio::RadioStatus& outcome)
    {
        const auto taken = mailbox.take(kNoWait);
        ASSERT_TRUE(taken.has_value());
        mailbox.complete(taken->ticket, {outcome, {}});
    }
};

// uses-cert: stamp GOLD 03D1-6A54-6C67-1155
TEST(RadioMailbox, HandsTheReplyOfTheRadioTaskToTheCaller)
{
    Rig rig;
    rig.signals.duringWait = [&] {
        rig.serve(std::unexpected(radio::RadioError::Bus));
    };
    const auto reply = rig.mailbox.submit(command::Refresh{}, kDeadline);
    ASSERT_TRUE(reply.has_value());
    EXPECT_EQ(reply->outcome.error(), radio::RadioError::Bus);
    EXPECT_EQ(rig.signals.workRaised, 1);
    EXPECT_EQ(rig.signals.replies.size(), 1);
}

// uses-cert: stamp GOLD E10B-D6EB-C2ED-EF37
TEST(RadioMailbox, NeverRunsACommandWhoseCallerTimedOut)
{
    Rig rig;
    const auto reply = rig.mailbox.submit(command::Shutdown{}, kDeadline);
    EXPECT_EQ(reply.error(), QueueFailure::Timeout);
    rig.signals.uptime = 0;
    EXPECT_FALSE(rig.mailbox.take(kNoWait).has_value());
}

// uses-cert: stamp GOLD 683D-04A3-04FE-6541
TEST(RadioMailbox, NeverStartsACommandPastItsDeadline)
{
    Rig rig;
    bool taken = true;
    rig.signals.duringWait = [&] {
        rig.signals.uptime = kDeadlineMs;
        taken = rig.mailbox.take(kNoWait).has_value();
    };
    const auto reply = rig.mailbox.submit(command::Shutdown{}, kDeadline);
    EXPECT_EQ(reply.error(), QueueFailure::Timeout);
    EXPECT_FALSE(taken);
}

// uses-cert: stamp GOLD 3C56-6C79-7E19-3F94
TEST(RadioMailbox, RefusesADeadlineAlreadyPassed)
{
    Rig rig;
    rig.signals.uptime = radio_shell_test::kLaterMs;
    const auto reply = rig.mailbox.submit(command::Refresh{}, kDeadline);
    EXPECT_EQ(reply.error(), QueueFailure::Timeout);
    EXPECT_EQ(rig.signals.workRaised, 0);
}

// uses-cert: stamp GOLD B4BD-91B1-4AA1-F410
TEST(RadioMailbox, AReplyAfterTheCallerLeftIsDroppedAndTheSlotFreed)
{
    Rig rig;
    std::optional<radio_shell::TakenCommand> taken;
    rig.signals.duringWait = [&] { taken = rig.mailbox.take(kNoWait); };
    const auto reply = rig.mailbox.submit(command::Refresh{}, kDeadline);
    EXPECT_EQ(reply.error(), QueueFailure::Timeout);
    ASSERT_TRUE(taken.has_value());
    rig.mailbox.complete(taken->ticket, {{}, {}});
    EXPECT_TRUE(rig.signals.replies.empty());
}

/// Posts from inside the waits until every slot is taken, then once more.
// uses-cert: stamp GOLD FFD0-8758-E693-C35A
void fill(Rig& rig, std::size_t held, QueueFailure& refused)
{
    if (held == radio_shell::kRadioQueueDepth) {
        const auto extra = rig.mailbox.submit(
            command::Refresh{},
            core::Instant<core::ms>{core::Delay<core::ms>{
                radio_shell_test::kLaterMs}});
        refused = extra.error();
        return;
    }
    rig.signals.duringWait = [&rig, held, &refused] {
        fill(rig, held + 1, refused);
    };
    static_cast<void>(rig.mailbox.submit(command::Refresh{}, kDeadline));
}

// uses-cert: stamp GOLD 00F8-E76B-70A2-7136
TEST(RadioMailbox, AnswersFullAtOnceWhenEverySlotIsTaken)
{
    Rig rig;
    QueueFailure refused = QueueFailure::Timeout;
    fill(rig, 0, refused);
    EXPECT_EQ(refused, QueueFailure::Full);
    EXPECT_EQ(rig.signals.workRaised, radio_shell::kRadioQueueDepth);
}

// uses-cert: stamp GOLD 90AB-18E7-F7C4-DB66
TEST(RadioMailbox, GivesTheCommandsInTheOrderTheyCame)
{
    Rig rig;
    std::vector<std::size_t> order;
    rig.signals.duringWait = [&] {
        rig.signals.duringWait = [&] {
            for (auto next = rig.mailbox.take(kNoWait); next;
                 next = rig.mailbox.take(kNoWait)) {
                order.push_back(next->command.index());
                rig.mailbox.complete(next->ticket, {{}, {}});
            }
        };
        static_cast<void>(rig.mailbox.submit(command::Shutdown{}, kDeadline));
    };
    static_cast<void>(rig.mailbox.submit(command::StopService{}, kDeadline));
    const std::vector<std::size_t> expected = {
        radio::RadioCommand{command::StopService{}}.index(),
        radio::RadioCommand{command::Shutdown{}}.index()};
    EXPECT_EQ(order, expected);
}

}  // namespace
