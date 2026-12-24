// uses-cert: stamp-file GOLD 0CFF-1D91-81EB-E2F7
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

}  // namespace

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
