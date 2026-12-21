// uses-cert: stamp-file GOLD F245-5EFB-F572-BD4E
/// @file
/// Host tests of the audio mailbox: order, capacity, timeouts and the hand
/// over between two threads.

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <thread>
#include <variant>
#include <vector>

#include "dsp/audio_mailbox.hpp"
#include "dsp_test_constants.hpp"
#include "mailbox_test_constants.hpp"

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

/// What the waiter of one raced command was told.
// uses-cert: stamp GOLD 5DFB-C8E9-57B1-E32C
struct Raced {
    /// The command.
    Ticket ticket;
    /// Its waiter's answer.
    Outcome told;
};

/// Submits commands and gives up at once on each, then raises done.
// uses-cert: stamp GOLD D55D-DC78-5BD0-C546
void giveUpOnEach(dsp::AudioMailbox& mailbox, std::vector<Raced>& raced,
                  std::atomic<bool>& done)
{
    for (std::size_t i = 0; i < dsp::test::kRacedCommands; ++i) {
        const auto ticket = mailbox.submit(dsp::Mute{});
        if (!ticket) {
            continue;
        }
        if (i % 2 != 0) {
            std::this_thread::yield();
        }
        raced.push_back({*ticket, mailbox.awaitResult(*ticket, kNoWait)});
    }
    done = true;
}

/// Plays the DSP task until done; gives the tickets it took.
// uses-cert: stamp GOLD 8752-E706-13B1-DC40
std::vector<Ticket> serveUntil(dsp::AudioMailbox& mailbox,
                               const std::atomic<bool>& done)
{
    std::vector<Ticket> taken;
    while (!done) {
        if (const auto next = mailbox.takeNext()) {
            taken.push_back(next->ticket);
            std::this_thread::yield();
            mailbox.complete(next->ticket, {});
        }
    }
    return taken;
}

/// Submits commands and waits long for each; counts the answers that say
/// the chip is unpowered, then raises done.
// uses-cert: stamp GOLD A169-9356-E146-5D36
void waitForRefusals(dsp::AudioMailbox& mailbox, std::size_t& refused,
                     std::atomic<bool>& done)
{
    for (std::size_t i = 0; i < dsp::test::kProducedCommands; ++i) {
        const auto ticket = mailbox.submit(dsp::Mute{});
        if (!ticket) {
            continue;
        }
        const auto told = mailbox.awaitResult(*ticket, kLongWait);
        if (!told && told.error() == dsp::DspError::NotPowered) {
            ++refused;
        }
    }
    done = true;
}

/// True when what the waiter was told agrees with what the DSP side did.
// uses-cert: stamp GOLD 455E-3850-27EE-C00F
bool truthful(const Raced& raced, const std::vector<Ticket>& taken)
{
    const bool ran = std::ranges::find(taken, raced.ticket) != taken.end();
    if (raced.told) {
        return ran;
    }
    const auto expected = ran ? dsp::DspError::OutcomeUnknown
                              : dsp::DspError::Timeout;
    return raced.told.error() == expected;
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

/// A command that timed out while queued is never handed to the DSP side.
// uses-cert: stamp GOLD FD42-6FEA-FA56-53D7
TEST(AudioMailbox, TimedOutQueuedCommandIsCancelled)
{
    dsp::AudioMailbox mailbox;
    const auto ticket = mailbox.submit(
        dsp::SetVolumeDb{dsp::test::kFullDb}).value();
    EXPECT_EQ(mailbox.awaitResult(ticket, kNoWait).error(),
              dsp::DspError::Timeout);
    EXPECT_FALSE(mailbox.takeNext());
}

/// Cancelling one command keeps the others in their order.
// uses-cert: stamp GOLD 7848-0A5C-5C12-F5EF
TEST(AudioMailbox, CancellingKeepsTheOrderOfTheOthers)
{
    dsp::AudioMailbox mailbox;
    const auto first = mailbox.submit(dsp::Mute{}).value();
    const auto middle = mailbox.submit(dsp::Unmute{}).value();
    const auto last = mailbox.submit(dsp::Mute{}).value();
    ASSERT_FALSE(mailbox.awaitResult(middle, kNoWait));
    const auto next = mailbox.takeNext();
    const auto after = mailbox.takeNext();
    ASSERT_TRUE(next && after);
    EXPECT_EQ(next->ticket, first);
    EXPECT_EQ(after->ticket, last);
    EXPECT_FALSE(mailbox.takeNext());
}

/// Cancelled commands give their room back at once.
// uses-cert: stamp GOLD 80FC-DD35-4CC9-D7F8
TEST(AudioMailbox, CancelledCommandsFreeTheirSlots)
{
    dsp::AudioMailbox mailbox;
    for (const Ticket ticket : fill(mailbox)) {
        ASSERT_FALSE(mailbox.awaitResult(ticket, kNoWait));
    }
    EXPECT_TRUE(mailbox.submit(dsp::Mute{}));
}

/// A command already taken has an unknown outcome, and its late answer is
/// dropped: no other ticket gets it.
// uses-cert: stamp GOLD 7B73-8554-3BE0-270D
TEST(AudioMailbox, TimedOutTakenCommandIsUnknownAndItsAnswerDropped)
{
    dsp::AudioMailbox mailbox;
    const auto late = mailbox.submit(dsp::Mute{}).value();
    const auto next = mailbox.takeNext();
    ASSERT_TRUE(next);
    EXPECT_EQ(mailbox.awaitResult(late, kNoWait).error(),
              dsp::DspError::OutcomeUnknown);
    const auto other = mailbox.submit(dsp::Unmute{}).value();
    mailbox.complete(next->ticket, std::unexpected(dsp::DspError::Spi));
    EXPECT_EQ(mailbox.awaitResult(late, kNoWait).error(),
              dsp::DspError::OutcomeUnknown);
    answer(mailbox);
    EXPECT_TRUE(mailbox.awaitResult(other, kNoWait));
}

/// The slot of an abandoned command is free again once it is answered.
// uses-cert: stamp GOLD B1E9-C58F-C64F-C7A8
TEST(AudioMailbox, AnsweredAbandonedCommandsFreeTheirSlots)
{
    dsp::AudioMailbox mailbox;
    const auto tickets = fill(mailbox);
    const auto next = mailbox.takeNext();
    ASSERT_TRUE(next);
    ASSERT_FALSE(mailbox.awaitResult(tickets.front(), kNoWait));
    ASSERT_FALSE(mailbox.submit(dsp::Mute{}));
    mailbox.complete(next->ticket, {});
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

/// An answer nobody has collected is never evicted: with every slot holding
/// one the mailbox is Busy, and each waiter still gets its own answer.
// uses-cert: stamp GOLD A00B-2677-EDA1-8991
TEST(AudioMailbox, UncollectedAnswersAreNeverEvicted)
{
    dsp::AudioMailbox mailbox;
    const auto tickets = fill(mailbox);
    for (std::size_t slot = 0; slot < tickets.size(); ++slot) {
        answer(mailbox);
    }
    EXPECT_EQ(mailbox.submit(dsp::Mute{}).error(), dsp::DspError::Busy);
    for (const Ticket ticket : tickets) {
        EXPECT_TRUE(mailbox.awaitResult(ticket, kNoWait));
    }
    EXPECT_TRUE(mailbox.submit(dsp::Mute{}));
}

/// A ticket no longer held is never reported as a success.
// uses-cert: stamp GOLD 254A-980D-8660-5D3A
TEST(AudioMailbox, CollectedTicketIsUnknown)
{
    dsp::AudioMailbox mailbox;
    const auto ticket = mailbox.submit(dsp::Mute{}).value();
    answer(mailbox);
    ASSERT_TRUE(mailbox.awaitResult(ticket, kNoWait));
    EXPECT_EQ(mailbox.awaitResult(ticket, kNoWait).error(),
              dsp::DspError::OutcomeUnknown);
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

/// A waiter gives up while the DSP side takes: Timeout means never taken,
/// anything else means taken. Also run under ThreadSanitizer.
// uses-cert: stamp GOLD DFD1-9488-5AD9-BE41
TEST(AudioMailbox, TimeoutRacingTakeStaysTruthful)
{
    dsp::AudioMailbox mailbox;
    std::vector<Raced> raced;
    std::atomic<bool> done = false;
    std::thread waiter{giveUpOnEach, std::ref(mailbox), std::ref(raced),
                       std::ref(done)};
    const auto taken = serveUntil(mailbox, done);
    waiter.join();
    for (const Raced& one : raced) {
        EXPECT_TRUE(truthful(one, taken));
    }
}

/// Queued and taken commands are both answered with the given cause.
// uses-cert: stamp GOLD 6AE7-F365-5274-A373
TEST(AudioMailbox, AbandoningAnswersQueuedAndTakenCommands)
{
    dsp::AudioMailbox mailbox;
    const auto taken = mailbox.submit(dsp::Mute{}).value();
    const auto queued = mailbox.submit(dsp::Unmute{}).value();
    ASSERT_TRUE(mailbox.takeNext());
    mailbox.abandonInFlight(dsp::DspError::Unhealthy);
    EXPECT_FALSE(mailbox.takeNext());
    EXPECT_EQ(mailbox.awaitResult(taken, kNoWait).error(),
              dsp::DspError::Unhealthy);
    EXPECT_EQ(mailbox.awaitResult(queued, kNoWait).error(),
              dsp::DspError::Unhealthy);
}

/// A late completion changes neither the answer given at abandoning nor an
/// answer already given.
// uses-cert: stamp GOLD 3958-33CB-CF36-427C
TEST(AudioMailbox, AbandoningKeepsAnswersAlreadyGiven)
{
    dsp::AudioMailbox mailbox;
    const auto done = mailbox.submit(dsp::Mute{}).value();
    answer(mailbox);
    const auto late = mailbox.submit(dsp::Unmute{}).value();
    const auto next = mailbox.takeNext();
    ASSERT_TRUE(next);
    mailbox.abandonInFlight(dsp::DspError::NotPowered);
    mailbox.complete(next->ticket, {});
    EXPECT_TRUE(mailbox.awaitResult(done, kNoWait));
    EXPECT_EQ(mailbox.awaitResult(late, kNoWait).error(),
              dsp::DspError::NotPowered);
}

/// A slot whose waiter gave up is free after abandoning.
// uses-cert: stamp GOLD 63F2-C337-03BB-1388
TEST(AudioMailbox, AbandoningFreesTheSlotsNobodyWaitsOn)
{
    dsp::AudioMailbox mailbox;
    const auto tickets = fill(mailbox);
    ASSERT_TRUE(mailbox.takeNext());
    ASSERT_FALSE(mailbox.awaitResult(tickets.front(), kNoWait));
    mailbox.abandonInFlight(dsp::DspError::NotPowered);
    EXPECT_TRUE(mailbox.submit(dsp::Mute{}));
    EXPECT_EQ(mailbox.submit(dsp::Mute{}).error(), dsp::DspError::Busy);
}

/// A waiter in another thread is woken by abandoning, with the DSP side
/// taking some commands and never completing them. Also run under
/// ThreadSanitizer.
// uses-cert: stamp GOLD 0D09-2E5C-215C-D774
TEST(AudioMailbox, AbandoningWakesAWaiterOfAnotherThread)
{
    dsp::AudioMailbox mailbox;
    std::size_t refused = 0;
    std::atomic<bool> done = false;
    std::thread waiter{waitForRefusals, std::ref(mailbox), std::ref(refused),
                       std::ref(done)};
    while (!done) {
        static_cast<void>(mailbox.takeNext());
        std::this_thread::yield();
        mailbox.abandonInFlight(dsp::DspError::NotPowered);
    }
    waiter.join();
    EXPECT_EQ(refused, dsp::test::kProducedCommands);
}
