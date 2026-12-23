// uses-cert: stamp-file GOLD 319F-25AE-09C9-CB26
/// @file
/// Host tests of the read-only check of U14 in the DSP task.

#include <gtest/gtest.h>

#include <thread>

#include "core/crc32.hpp"

#include "dsp/dsp_service_constants.hpp"
#include "mailbox_test_constants.hpp"
#include "safeload_log.hpp"
#include "u14_bench.hpp"
#include "u14_test_constants.hpp"

namespace {

using dsp::test::U14Bench;
using dsp::U14Refusal;
using dsp::U14State;
using State = dsp::DspState;

/// A bench whose DSP already runs the audio program.
// uses-cert: stamp GOLD 4673-FB98-B327-F6D2
struct Running : U14Bench {
    // uses-cert: stamp GOLD 64A2-A4E3-2A96-524C
    Running()
    {
        task.tick();
        chip.link.store(data.bootBytes);
    }

    /// Ticks until the read has started.
    // uses-cert: stamp GOLD CB3E-2BF9-1F93-49D3
    void startReading()
    {
        ASSERT_TRUE(request());
        task.tick();
        ASSERT_EQ(u14.report().phase, dsp::U14Phase::Reading);
    }

    /// The refusal the last operation ended with.
    // uses-cert: stamp GOLD D8E9-C4D4-8DC7-0440
    U14Refusal endedWith()
    {
        return std::get<U14Refusal>(*u14.report().failure);
    }
};

/// The word the last block that covers this cell gave it.
// uses-cert: stamp GOLD B3DB-A60A-01F4-D56A
std::int32_t blockWord(
    const dsp::fakes::FakeAdauBus& bus, std::uint16_t cell)
{
    std::int32_t held = 0;
    for (const dsp::fakes::BusWrite& write : bus.writes()) {
        const std::size_t at =
            static_cast<std::size_t>(cell - write.address)
            * dsp::kMemoryWordBytes;
        if (write.address <= cell && at < write.data.size()) {
            const auto from = write.data.begin()
                + static_cast<std::ptrdiff_t>(at);
            held = dsp::test::busWord(
                {cell, {from, from + dsp::kMemoryWordBytes}});
        }
    }
    return held;
}

}  // namespace

/// The silence before the loan is lifted by the download that follows.
/// Nothing is written when the chip is given back: its program is not ours.
// uses-cert: stamp GOLD 3FDD-199B-11DC-D556
TEST(U14Service, TheDownloadAfterTheLoanLiftsItsSilence)
{
    Running bench;
    ASSERT_TRUE(bench.lending.maintenance.beginMaintenance());
    const auto lent = bench.dsp.board.bus.writes().size();
    bench.lending.maintenance.endMaintenance();
    EXPECT_EQ(bench.dsp.board.bus.writes().size(), lent);
    bench.dsp.step();
    ASSERT_EQ(bench.dsp.service.state(), State::Running);
    for (const std::uint16_t cell : {dsp::test::kSourceMuteLeftCell,
                                     dsp::test::kSourceMuteRightCell}) {
        EXPECT_EQ(blockWord(bench.dsp.board.bus, cell),
            dsp::test::kUnityCell);
    }
}

/// Nothing is read and nothing is known until a command arrives.
// uses-cert: stamp GOLD BADC-711A-F817-3B24
TEST(U14Service, NothingHappensWithoutARequest)
{
    Running bench;
    bench.task.tick();
    EXPECT_TRUE(bench.chip.link.commands.empty());
    EXPECT_EQ(bench.u14.report().state, U14State::NotVerified);
    EXPECT_EQ(bench.dsp.service.state(), State::Running);
}

/// The whole path: audio lent, chip read, verdict, program back.
// uses-cert: stamp GOLD 5D94-8B96-9673-6C58
TEST(U14Service, ReadsComparesAndGivesTheDspBack)
{
    Running bench;
    bench.startReading();
    EXPECT_EQ(bench.dsp.service.state(), State::Maintenance);
    bench.finish();
    const auto report = bench.u14.report();
    EXPECT_EQ(report.state, U14State::Same);
    EXPECT_FALSE(report.failure);
    EXPECT_EQ(report.done.value(), dsp::kU14WholePercent);
    EXPECT_EQ(report.observed,
        core::Crc32{core::crc32(bench.data.bootBytes)});
    EXPECT_TRUE(report.checkedAt);
    bench.task.tick();
    EXPECT_EQ(bench.dsp.service.state(), State::Running);
}

/// Audio commands are told Busy while the chip is lent.
// uses-cert: stamp GOLD 2A19-59C7-6E9B-3BA3
TEST(U14Service, AudioCommandsAreBusyWhileReading)
{
    Running bench;
    bench.startReading();
    const auto ticket = bench.dsp.mailbox.submit(dsp::Mute{});
    ASSERT_TRUE(ticket);
    bench.task.tick();
    EXPECT_EQ(
        bench.dsp.mailbox.awaitResult(*ticket, dsp::test::kNoWait).error(),
        dsp::DspError::Busy);
}

/// One read at a time; an update or the bridge refuse without any traffic.
// uses-cert: stamp GOLD 08A3-EFF8-B572-3CCB
TEST(U14Service, ARequestIsRefusedWithoutTraffic)
{
    Running bench;
    bench.others.ota.receiving = true;
    EXPECT_EQ(bench.request().error(), U14Refusal::UpdateRunning);
    bench.others.ota.receiving = false;
    bench.others.bridge.now = dsp::BridgeState::Listening;
    EXPECT_EQ(bench.request().error(), U14Refusal::BridgeActive);
    bench.others.bridge.now = dsp::BridgeState::Connected;
    EXPECT_EQ(bench.request().error(), U14Refusal::BridgeActive);
    bench.others.bridge.now = dsp::BridgeState::Closed;
    bench.dsp.board.power.switchOff();
    EXPECT_EQ(bench.request().error(), U14Refusal::AnalogOff);
    bench.dsp.board.power.switchOn();
    ASSERT_TRUE(bench.request());
    EXPECT_EQ(bench.request().error(), U14Refusal::Busy);
    EXPECT_TRUE(bench.chip.link.commands.empty());
}

/// Only HTTP may ask.
// uses-cert: stamp GOLD 469A-432F-F22F-B98B
TEST(U14Service, OnlyACommandOverHttpMakesARequest)
{
    const auto ble = dsp::U14Check::make(
        dsp::test::commandFrom(platform::CommandSource::Ble));
    ASSERT_FALSE(ble);
    EXPECT_EQ(ble.error(), U14Refusal::WrongSource);
}

/// An update, the bridge or a lost supply end a read already started.
// uses-cert: stamp GOLD AE94-5C36-6DA4-2DED
TEST(U14Service, AConditionLostEndsTheRead)
{
    Running bench;
    bench.startReading();
    bench.others.ota.receiving = true;
    bench.task.tick();
    EXPECT_EQ(bench.endedWith(), U14Refusal::UpdateRunning);
    EXPECT_EQ(bench.u14.report().state, U14State::NotVerified);
    bench.others.ota.receiving = false;
    bench.task.tick();
    EXPECT_EQ(bench.dsp.service.state(), State::Running);
    bench.startReading();
    bench.dsp.board.power.switchOff();
    bench.task.tick();
    EXPECT_EQ(bench.endedWith(), U14Refusal::AnalogOff);
    EXPECT_EQ(bench.dsp.service.state(), State::AnalogOff);
}

/// A condition that changes between the command and the task stops it before
/// the chip is touched.
// uses-cert: stamp GOLD B4B1-8B17-21A5-23EC
TEST(U14Service, ALateConditionLeavesTheDspAlone)
{
    Running bench;
    ASSERT_TRUE(bench.request());
    bench.others.bridge.now = dsp::BridgeState::Listening;
    bench.task.tick();
    EXPECT_EQ(bench.endedWith(), U14Refusal::BridgeActive);
    EXPECT_EQ(bench.dsp.service.state(), State::Running);
    EXPECT_TRUE(bench.chip.link.commands.empty());
}

/// A read error is Unreadable and the audio program comes back.
// uses-cert: stamp GOLD 0C92-F15F-7070-C62F
TEST(U14Service, AReadErrorIsUnreadableAndTheProgramReturns)
{
    Running bench;
    bench.chip.link.failAt = dsp::test::kFailedTransaction;
    ASSERT_TRUE(bench.request());
    bench.finish();
    EXPECT_EQ(bench.u14.report().state, U14State::Unreadable);
    EXPECT_EQ(std::get<dsp::U14Error>(*bench.u14.report().failure),
        dsp::U14Error::Bus);
    bench.task.tick();
    EXPECT_EQ(bench.dsp.service.state(), State::Running);
}

/// A writer that does not start proves nothing about the chip.
// uses-cert: stamp GOLD FB1E-30C3-82BA-B42D
TEST(U14Service, AWriterThatDoesNotStartReadsNothing)
{
    Running bench;
    ASSERT_TRUE(bench.request());
    bench.dsp.serve(dsp::test::kPllLockAddress, 0);
    bench.task.tick();
    EXPECT_EQ(std::get<dsp::U14Error>(*bench.u14.report().failure),
        dsp::U14Error::WriterStart);
    EXPECT_EQ(bench.u14.report().state, U14State::NotVerified);
    EXPECT_TRUE(bench.chip.link.commands.empty());
    EXPECT_EQ(bench.u14.activity(), dsp::U14Activity::Idle);
}

/// Other tasks may ask and look while the DSP task reads.
// uses-cert: stamp GOLD 0170-52CA-8B7D-6B8F
TEST(U14Service, IsAskedFromAnotherThreadWhileItWorks)
{
    Running bench;
    ASSERT_TRUE(bench.request());
    std::jthread other{[&bench](const std::stop_token& stop) {
        while (!stop.stop_requested()) {
            static_cast<void>(bench.u14.report());
            static_cast<void>(bench.request());
        }
    }};
    for (std::size_t tick = 0; tick < dsp::test::kConcurrentTicks; ++tick) {
        bench.task.tick();
    }
    other.request_stop();
    other.join();
    bench.finish();
    EXPECT_EQ(bench.u14.report().state, U14State::Same);
}

/// The silence before the reset is not the user's mute: a change of source
/// after the read lets the audio through again.
// uses-cert: stamp GOLD 7691-186E-E745-3DBC
TEST(U14Service, TheSilenceBeforeTheResetIsNotKept)
{
    Running bench;
    ASSERT_TRUE(bench.request());
    bench.finish();
    bench.task.tick();
    ASSERT_TRUE(bench.dsp.controls.selectSource(dsp::SourceIndex::Bluetooth));
    EXPECT_EQ(dsp::test::wordsOf(
                  bench.dsp.board.bus, dsp::test::kSourceMuteLeftCell)
                  .back(),
        dsp::test::kUnityCell);
}
