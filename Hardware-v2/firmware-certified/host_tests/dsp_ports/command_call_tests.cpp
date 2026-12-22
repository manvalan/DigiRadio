// uses-cert: stamp-file GOLD 752D-1618-8ED8-08CD
/// @file
/// Host tests of how long one command waits for its answer.

#include <gtest/gtest.h>

#include <latch>
#include <optional>
#include <stop_token>
#include <thread>

#include "dsp_ports/command_call.hpp"
#include "dsp_ports_test_constants.hpp"
#include "timed.hpp"

namespace {

namespace values = dsp_ports::test;
using Taken = std::optional<dsp::AudioMailbox::Pending>;

/// The first command queued, or none when asked to stop before one comes.
// uses-cert: stamp GOLD 0B42-0645-5333-B186
Taken takeQueued(const std::stop_token& stop, dsp::AudioMailbox& mailbox)
{
    Taken next = mailbox.takeNext();
    while (!next && !stop.stop_requested()) {
        std::this_thread::yield();
        next = mailbox.takeNext();
    }
    return next;
}

}  // namespace

/// An answer that comes late, but inside the wait, is the outcome.
// uses-cert: stamp GOLD C008-EC8D-E94C-6062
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
// uses-cert: stamp GOLD 64BB-B652-1446-6318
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
// uses-cert: stamp GOLD E634-8EFC-F393-B5EC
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
