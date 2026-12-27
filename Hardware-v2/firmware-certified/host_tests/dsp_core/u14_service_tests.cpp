// uses-cert: stamp-file GOLD B63F-1DCB-5450-6DFE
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
// uses-cert: stamp GOLD 75B4-A6C7-86DE-2F2C
struct Running : U14Bench {
    // uses-cert: stamp GOLD E6C2-70B2-FA5D-0BEF
    Running()
    {
        task.tick();
        chip.link.store(data.bootBytes);
    }

    /// Ticks until the read has started.
    // uses-cert: stamp GOLD CA5F-B911-48C5-4DBC
    void startReading()
    {
        ASSERT_TRUE(request());
        task.tick();
        ASSERT_EQ(u14.report().phase, dsp::U14Phase::Reading);
    }

    /// The refusal the last operation ended with.
    // uses-cert: stamp GOLD 860E-7296-D3F2-99B2
    U14Refusal endedWith()
    {
        return std::get<U14Refusal>(*u14.report().failure);
    }
};

/// Expects every command sent to U14 to be one that reads it.
// uses-cert: stamp GOLD EE50-425A-6FD2-2497
void expectOnlyReads(const std::vector<dsp::test::Buffer>& commands)
{
    constexpr std::array kReads{dsp::kU14OpRead, dsp::kU14OpReadStatus,
        dsp::kU14OpSignature};
    EXPECT_FALSE(commands.empty());
    for (const auto& command : commands) {
        EXPECT_EQ(std::ranges::count(kReads, command.front()), 1);
    }
}

}  // namespace

/// Nothing is read and nothing is known until a command arrives.
// uses-cert: stamp GOLD 9711-A06C-EF4B-0067
TEST(U14Service, NothingHappensWithoutARequest)
{
    Running bench;
    bench.task.tick();
    EXPECT_TRUE(bench.chip.link.commands.empty());
    EXPECT_EQ(bench.u14.report().state, U14State::NotVerified);
    EXPECT_EQ(bench.dsp.service.state(), State::Running);
}

/// The whole path: audio lent, chip read, verdict, program back.
// uses-cert: stamp GOLD 8CA7-6AA7-4664-AA04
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
// uses-cert: stamp GOLD 9A8A-EE58-9507-52AD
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
// uses-cert: stamp GOLD 6DE7-7D1A-0ED2-A91F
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
// uses-cert: stamp GOLD 534E-5FC6-3B39-08D2
TEST(U14Service, OnlyACommandOverHttpMakesARequest)
{
    const auto ble = dsp::U14Check::make(
        dsp::test::commandFrom(platform::CommandSource::Ble));
    ASSERT_FALSE(ble);
    EXPECT_EQ(ble.error(), U14Refusal::WrongSource);
}

/// An update, the bridge or a lost supply end a read already started.
// uses-cert: stamp GOLD E97A-CCB9-FF95-B035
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
// uses-cert: stamp GOLD 2E83-E79E-1F4B-8106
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
// uses-cert: stamp GOLD 344E-04D9-378F-281C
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
// uses-cert: stamp GOLD 39A3-EAFA-EA02-1946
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
// uses-cert: stamp GOLD BEC4-3EC1-E326-EDFA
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

/// The silence before the reset is not the user's mute: nothing keeps the
/// audio closed after the read.
// uses-cert: stamp GOLD B90E-785A-29DC-C84A
TEST(U14Service, TheSilenceBeforeTheResetIsNotKept)
{
    Running bench;
    ASSERT_TRUE(bench.request());
    bench.finish();
    bench.task.tick();
    EXPECT_EQ(bench.dsp.controls.muteWish(), dsp::MuteState::Passing);
}

/// The idle switch-off cuts the rail of U14: the read ends as a failure,
/// nothing is stored, the DSP is given back and the next read is accepted.
// uses-cert: stamp GOLD 3846-3E07-69D8-C2B5
TEST(IdleInstall, ACutDuringTheU14ReadEndsItWithoutWriting)
{
    Running bench;
    bench.startReading();
    bench.task.tick();
    bench.task.tick();
    ASSERT_EQ(bench.u14.activity(), dsp::U14Activity::Busy);
    bench.dsp.board.power.switchOff();
    bench.task.tick();
    ASSERT_TRUE(bench.u14.report().failure);
    EXPECT_EQ(bench.endedWith(), U14Refusal::AnalogOff);
    EXPECT_EQ(bench.u14.activity(), dsp::U14Activity::Idle);
    expectOnlyReads(bench.chip.link.commands);

    bench.dsp.board.power.switchOn();
    bench.task.tick();
    ASSERT_TRUE(bench.request());
    bench.finish();
    EXPECT_EQ(bench.u14.report().state, U14State::Same);
}
