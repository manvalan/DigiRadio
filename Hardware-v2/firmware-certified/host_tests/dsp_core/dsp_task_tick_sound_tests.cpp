// uses-cert: stamp-file GOLD 785D-0798-103F-32F1
/// @file
/// Host tests of the sound changes carried out by the DSP task tick.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>

#include "sounding_bank.hpp"
#include "dsp/cell_read.hpp"
#include "dsp_test_constants.hpp"
#include "eq_test_constants.hpp"
#include "mailbox_test_constants.hpp"
#include "task_bench.hpp"

namespace {

using dsp::test::kNoWait;
using dsp::test::TaskBench;

/// The reference band in the first stage of the profile.
// uses-cert: stamp GOLD F7ED-B07B-19F5-B1DF
dsp::ProfileBands oneBand()
{
    dsp::ProfileBands bands;
    bands.stages.front() = dsp::EqBandSetting::make(dsp::test::kRefCenterHz,
                                                    dsp::test::kRefQ,
                                                    dsp::test::kRefGainDb)
                               .value();
    return bands;
}

/// Submits the change of one band and ticks once; gives the ticket.
// uses-cert: stamp GOLD 3B37-550C-F7DB-96C5
dsp::AudioMailbox::Ticket submitted(TaskBench& bench)
{
    const auto ticket =
        bench.mailbox.submit(dsp::ChangeFeature{oneBand()}).value();
    bench.task.tick();
    return ticket;
}

/// The first word of the first profile stage on the chip.
// uses-cert: stamp GOLD 6FF7-4CF6-5B61-3690
std::int32_t firstWord(TaskBench& bench)
{
    return dsp::test::heard(bench.board.bus, bench.sound.banks,
                            dsp::test::kFirstProfileStage)
        .front();
}

/// The wanted band of the first profile stage as published.
// uses-cert: stamp GOLD C115-E4B9-EAD4-369E
dsp::EqStageSetting published(const TaskBench& bench)
{
    return bench.snapshot.latest().sound.eq.at(
        dsp::test::kFirstProfileStage);
}

}  // namespace

/// The change is written, published and then answered.
// uses-cert: stamp GOLD EC9C-30B4-3D12-DB60
TEST(DspTaskTickSound, CarriesOutAChangeAndPublishesIt)
{
    TaskBench bench;
    bench.task.tick();
    const auto ticket = submitted(bench);
    EXPECT_TRUE(bench.mailbox.awaitResult(ticket, kNoWait));
    EXPECT_EQ(firstWord(bench), dsp::test::kRefWords.front());
    EXPECT_EQ(published(bench), oneBand().stages.front());
}

/// Without the supply the change is refused and nothing is wanted.
// uses-cert: stamp GOLD F37D-9859-C5F4-0A59
TEST(DspTaskTickSound, RefusesAChangeWithoutSupply)
{
    TaskBench bench;
    bench.board.power.switchOff();
    const auto ticket = submitted(bench);
    EXPECT_EQ(bench.mailbox.awaitResult(ticket, kNoWait).error(),
              dsp::DspError::NotPowered);
    EXPECT_FALSE(published(bench));
}

/// A new download gets the wanted bands again, without a command.
// uses-cert: stamp GOLD 228F-D0AB-8BA3-C8FC
TEST(DspTaskTickSound, ReappliesTheSoundAfterANewStart)
{
    TaskBench bench;
    bench.task.tick();
    ASSERT_TRUE(bench.mailbox.awaitResult(submitted(bench), kNoWait));
    bench.board.power.switchOff();
    bench.task.tick();
    EXPECT_EQ(published(bench), oneBand().stages.front());
    bench.preload(
        dsp::v6::kEqBBase.at(dsp::test::kFirstProfileStage), 0);
    bench.board.power.switchOn();
    bench.task.tick();
    EXPECT_EQ(firstWord(bench), dsp::test::kRefWords.front());
}

/// While the sound is held, bands the chip may have lost are not written
/// again by the tick: an equalizer with gains would raise the sound. They
/// come once the sound is released.
// uses-cert: stamp GOLD A7EF-CB73-346D-76DD
TEST(DspTaskTickSound, KeepsTheLostBandsWhileTheSoundIsHeld)
{
    TaskBench bench;
    bench.task.tick();
    ASSERT_TRUE(bench.mailbox.awaitResult(submitted(bench), kNoWait));
    bench.hold.hold(dsp::HoldReason::Stopping);
    bench.preload(dsp::test::kEqBases.at(dsp::test::kFirstProfileStage), 0);
    bench.sound.features.invalidate();
    bench.task.tick();
    EXPECT_EQ(firstWord(bench), 0);
    bench.hold.release(dsp::HoldReason::Stopping);
    bench.task.tick();
    EXPECT_EQ(firstWord(bench), dsp::test::kRefWords.front());
}
