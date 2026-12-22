// uses-cert: stamp-file GOLD 80EC-E10A-2A11-9ECF
/// @file
/// Host tests of the sound changes carried out by the DSP task tick.

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>

#include "dsp/cell_read.hpp"
#include "dsp_test_constants.hpp"
#include "eq_test_constants.hpp"
#include "mailbox_test_constants.hpp"
#include "task_bench.hpp"

namespace {

using dsp::test::kNoWait;
using dsp::test::TaskBench;

/// The reference band in the first stage of the profile.
// uses-cert: stamp GOLD 2DAD-A237-3711-D2E8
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
// uses-cert: stamp GOLD 3650-D74A-FA9B-6209
dsp::AudioMailbox::Ticket submitted(TaskBench& bench)
{
    const auto ticket =
        bench.mailbox.submit(dsp::ChangeFeature{oneBand()}).value();
    bench.task.tick();
    return ticket;
}

/// The first word of the first profile stage on the chip.
// uses-cert: stamp GOLD F401-0482-ADEF-5403
std::int32_t firstWord(TaskBench& bench)
{
    return dsp::readCellWord(
               bench.board.bus,
               dsp::test::kEqBases.at(dsp::test::kFirstProfileStage))
        .value();
}

/// The wanted band of the first profile stage as published.
// uses-cert: stamp GOLD 6C94-7AA2-E5DA-7B16
dsp::EqStageSetting published(const TaskBench& bench)
{
    return bench.snapshot.latest().sound.eq.at(
        dsp::test::kFirstProfileStage);
}

}  // namespace

/// The change is written, published and then answered.
// uses-cert: stamp GOLD 8029-3CBD-D856-A183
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
// uses-cert: stamp GOLD 0A30-FBF3-F7AF-B457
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
// uses-cert: stamp GOLD 786C-3D12-D072-E47F
TEST(DspTaskTickSound, ReappliesTheSoundAfterANewStart)
{
    TaskBench bench;
    bench.task.tick();
    ASSERT_TRUE(bench.mailbox.awaitResult(submitted(bench), kNoWait));
    bench.board.power.switchOff();
    bench.task.tick();
    EXPECT_EQ(published(bench), oneBand().stages.front());
    bench.preload(dsp::test::kEqBases.at(dsp::test::kFirstProfileStage), 0);
    bench.board.power.switchOn();
    bench.task.tick();
    EXPECT_EQ(firstWord(bench), dsp::test::kRefWords.front());
}
