// uses-cert: stamp-file GOLD 4A14-12BE-86DE-474A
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

constexpr radio::Deadline kDeadline{kDeadlineMs};

/// The mailbox over the fakes.
// uses-cert: stamp GOLD 44BF-0B7C-F0F1-8838
struct Rig {
    radio_shell_test::FakeRadioSignals signals;
    radio_shell::RadioMailbox mailbox{signals, signals};

    /// Takes one command and answers it with this outcome.
    // uses-cert: stamp GOLD F7DC-B306-BD19-FC1A
    void serve(const radio::RadioStatus& outcome)
    {
        const auto taken = mailbox.take({});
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

// uses-cert: stamp GOLD 6565-C993-D94F-38A7
TEST(RadioMailbox, NeverRunsACommandWhoseCallerTimedOut)
{
    Rig rig;
    const auto reply = rig.mailbox.submit(command::Shutdown{}, kDeadline);
    EXPECT_EQ(reply.error(), QueueFailure::Timeout);
    rig.signals.now = 0;
    EXPECT_FALSE(rig.mailbox.take({}).has_value());
}

// uses-cert: stamp GOLD 5501-ACA7-D76B-B52C
TEST(RadioMailbox, NeverStartsACommandPastItsDeadline)
{
    Rig rig;
    bool taken = true;
    rig.signals.duringWait = [&] {
        rig.signals.now = kDeadlineMs;
        taken = rig.mailbox.take({}).has_value();
    };
    const auto reply = rig.mailbox.submit(command::Shutdown{}, kDeadline);
    EXPECT_EQ(reply.error(), QueueFailure::Timeout);
    EXPECT_FALSE(taken);
}

// uses-cert: stamp GOLD 3856-ED68-E9FC-1608
TEST(RadioMailbox, RefusesADeadlineAlreadyPassed)
{
    Rig rig;
    rig.signals.now = radio_shell_test::kLaterMs;
    const auto reply = rig.mailbox.submit(command::Refresh{}, kDeadline);
    EXPECT_EQ(reply.error(), QueueFailure::Timeout);
    EXPECT_EQ(rig.signals.workRaised, 0);
}

// uses-cert: stamp GOLD CBCE-693D-010B-558E
TEST(RadioMailbox, AReplyAfterTheCallerLeftIsDroppedAndTheSlotFreed)
{
    Rig rig;
    std::optional<radio_shell::TakenCommand> taken;
    rig.signals.duringWait = [&] { taken = rig.mailbox.take({}); };
    const auto reply = rig.mailbox.submit(command::Refresh{}, kDeadline);
    EXPECT_EQ(reply.error(), QueueFailure::Timeout);
    ASSERT_TRUE(taken.has_value());
    rig.mailbox.complete(taken->ticket, {{}, {}});
    EXPECT_TRUE(rig.signals.replies.empty());
}

/// Posts from inside the waits until every slot is taken, then once more.
// uses-cert: stamp GOLD A2FD-188D-EB46-C589
void fill(Rig& rig, std::size_t held, QueueFailure& refused)
{
    if (held == radio_shell::kRadioQueueDepth) {
        const auto extra = rig.mailbox.submit(
            command::Refresh{}, {radio_shell_test::kLaterMs});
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

// uses-cert: stamp GOLD 2795-7441-6483-F6D3
TEST(RadioMailbox, GivesTheCommandsInTheOrderTheyCame)
{
    Rig rig;
    std::vector<std::size_t> order;
    rig.signals.duringWait = [&] {
        rig.signals.duringWait = [&] {
            for (auto next = rig.mailbox.take({}); next;
                 next = rig.mailbox.take({})) {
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
