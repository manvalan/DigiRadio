// uses-cert: stamp-file GOLD 694E-459A-FDA7-8499
/// @file
/// Host tests of the audio mailbox: order, capacity, timeouts and the hand
/// over between two threads.

#include <gtest/gtest.h>

#include <cstddef>
#include <thread>
#include <variant>
#include <vector>

#include "dsp/audio_mailbox.hpp"
#include "dsp_test_constants.hpp"

namespace {

using dsp::test::kLongWait;
using dsp::test::kNoWait;
using dsp::test::kShortWait;
using Ticket = dsp::AudioMailbox::Ticket;
using Outcome = std::expected<void, dsp::DspError>;

/// Fills every slot of the mailbox with a mute and gives the tickets.
// uses-cert: stamp GOLD 2E2E-4FB2-A497-EE83
std::vector<Ticket> fill(dsp::AudioMailbox& mailbox)
{
    std::vector<Ticket> tickets;
    for (std::size_t slot = 0; slot < dsp::test::kMailboxSlots; ++slot) {
        tickets.push_back(mailbox.submit(dsp::Mute{}).value());
    }
    return tickets;
}

/// Takes the oldest command and answers it.
// uses-cert: stamp GOLD 6E63-0A61-3BC8-7489
void answer(dsp::AudioMailbox& mailbox, Outcome outcome = Outcome())
{
    const auto next = mailbox.takeNext();
    ASSERT_TRUE(next);
    mailbox.complete(next->ticket, outcome);
}

/// Submits volumes one after the other and waits for each answer.
// uses-cert: stamp GOLD 4435-D7AC-B79D-B80E
void produce(dsp::AudioMailbox& mailbox, std::size_t& answered)
{
    for (std::size_t i = 0; i < dsp::test::kProducedCommands; ++i) {
        const auto ticket = mailbox.submit(dsp::SetVolumeDb{
            dsp::test::kMidDb});
        if (ticket && mailbox.awaitResult(*ticket, kLongWait)) {
            ++answered;
        }
    }
}

}  // namespace

/// Commands leave in the order they came, with their values.
// uses-cert: stamp GOLD 73B6-FBE0-7F95-5352
TEST(AudioMailbox, GivesCommandsInOrder)
{
    dsp::AudioMailbox mailbox;
    ASSERT_TRUE(mailbox.submit(dsp::SetVolumeDb{dsp::test::kMidDb}));
    ASSERT_TRUE(mailbox.submit(dsp::Mute{}));
    ASSERT_TRUE(mailbox.submit(
        dsp::SetSourceIndex{dsp::SourceIndex::Beep}));
    const auto first = mailbox.takeNext();
    const auto second = mailbox.takeNext();
    const auto third = mailbox.takeNext();
    ASSERT_TRUE(first && second && third);
    EXPECT_EQ(std::get<dsp::SetVolumeDb>(first->command).db,
              dsp::test::kMidDb);
    EXPECT_TRUE(std::holds_alternative<dsp::Mute>(second->command));
    EXPECT_EQ(std::get<dsp::SetSourceIndex>(third->command).source,
              dsp::SourceIndex::Beep);
    EXPECT_FALSE(mailbox.takeNext());
}

/// A full mailbox says Busy, also while a command is being carried out.
// uses-cert: stamp GOLD 40A3-BCFB-1D1B-9C7A
TEST(AudioMailbox, FullIsBusy)
{
    dsp::AudioMailbox mailbox;
    fill(mailbox);
    ASSERT_TRUE(mailbox.takeNext());
    const auto refused = mailbox.submit(dsp::Unmute{});
    ASSERT_FALSE(refused);
    EXPECT_EQ(refused.error(), dsp::DspError::Busy);
}

/// Without an answer the waiter gets Timeout.
// uses-cert: stamp GOLD A1AD-62BF-BBEB-9FEC
TEST(AudioMailbox, NoAnswerIsTimeout)
{
    dsp::AudioMailbox mailbox;
    const auto ticket = mailbox.submit(dsp::Mute{}).value();
    const auto outcome = mailbox.awaitResult(ticket, kShortWait);
    ASSERT_FALSE(outcome);
    EXPECT_EQ(outcome.error(), dsp::DspError::Timeout);
}

/// An answer after the timeout is dropped, and no other ticket gets it.
// uses-cert: stamp GOLD E53D-2EA3-81A6-12A5
TEST(AudioMailbox, LateAnswerIsDropped)
{
    dsp::AudioMailbox mailbox;
    const auto late = mailbox.submit(dsp::Mute{}).value();
    ASSERT_FALSE(mailbox.awaitResult(late, kNoWait));
    const auto other = mailbox.submit(dsp::Unmute{}).value();
    answer(mailbox, std::unexpected(dsp::DspError::Spi));
    EXPECT_EQ(mailbox.awaitResult(other, kNoWait).error(),
              dsp::DspError::Timeout);
    EXPECT_EQ(mailbox.awaitResult(late, kNoWait).error(),
              dsp::DspError::Timeout);
}

/// The slot of an abandoned command is free again once it is answered.
// uses-cert: stamp GOLD 33A4-FE14-61C8-C00B
TEST(AudioMailbox, AnsweredAbandonedCommandsFreeTheirSlots)
{
    dsp::AudioMailbox mailbox;
    for (const Ticket ticket : fill(mailbox)) {
        ASSERT_FALSE(mailbox.awaitResult(ticket, kNoWait));
    }
    ASSERT_FALSE(mailbox.submit(dsp::Mute{}));
    answer(mailbox);
    EXPECT_TRUE(mailbox.submit(dsp::Mute{}));
}

/// Each ticket gets its own answer, whatever the order of the waiters.
// uses-cert: stamp GOLD 9DDF-C4A6-12FC-3980
TEST(AudioMailbox, AnswersTheRightTicket)
{
    dsp::AudioMailbox mailbox;
    const auto first = mailbox.submit(dsp::Mute{}).value();
    const auto second = mailbox.submit(dsp::Unmute{}).value();
    answer(mailbox);
    answer(mailbox, std::unexpected(dsp::DspError::Unhealthy));
    EXPECT_EQ(mailbox.awaitResult(second, kNoWait).error(),
              dsp::DspError::Unhealthy);
    EXPECT_TRUE(mailbox.awaitResult(first, kNoWait));
}

/// Answers nobody collects do not fill the mailbox for ever.
// uses-cert: stamp GOLD 2DE7-4302-AE79-5E18
TEST(AudioMailbox, UncollectedAnswersMakeRoomOldestFirst)
{
    dsp::AudioMailbox mailbox;
    const auto tickets = fill(mailbox);
    for (std::size_t slot = 0; slot < tickets.size(); ++slot) {
        answer(mailbox);
    }
    ASSERT_TRUE(mailbox.submit(dsp::Mute{}));
    EXPECT_FALSE(mailbox.awaitResult(tickets.front(), kNoWait));
    EXPECT_TRUE(mailbox.awaitResult(tickets.back(), kNoWait));
}

/// One thread produces, this one plays the DSP task; every command is
/// answered. Also run under ThreadSanitizer.
// uses-cert: stamp GOLD FBFA-911D-2B78-9FD3
TEST(AudioMailbox, ServesAnotherThread)
{
    dsp::AudioMailbox mailbox;
    std::size_t answered = 0;
    std::thread producer{produce, std::ref(mailbox), std::ref(answered)};
    std::size_t served = 0;
    while (served < dsp::test::kProducedCommands) {
        if (const auto next = mailbox.takeNext()) {
            mailbox.complete(next->ticket, {});
            ++served;
        }
        std::this_thread::yield();
    }
    producer.join();
    EXPECT_EQ(answered, dsp::test::kProducedCommands);
}
