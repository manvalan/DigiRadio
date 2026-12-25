// uses-cert: stamp-file GOLD 4BB4-570D-83C0-1386
/// @file
/// Host tests of the DSP service: one cooperative step at a time, with the
/// real boot, loader and committed program on fake ports.

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <span>
#include <string>
#include <vector>

#include "dsp/audio_constants.hpp"
#include "dsp/safeload.hpp"
#include "dsp/volume_readback.hpp"

#include "dsp/dsp_service.hpp"
#include "dsp/dsp_service_constants.hpp"
#include "dsp/register_span.hpp"
#include "core_status_test_constants.hpp"
#include "dsp_test_constants.hpp"
#include "v6_cell_test_constants.hpp"
#include "fakes.hpp"
#include "service_bench.hpp"
#include "sent_cells.hpp"

namespace {

using dsp::test::Bench;
using dsp::test::Buffer;
using dsp::test::registerBytes;
using dsp::test::sentToCell;
using State = dsp::DspState;

/// Steps the service many times.
// uses-cert: stamp GOLD 6858-DEEA-067F-E2F7
void tickMany(Bench& bench)
{
    for (std::uint32_t tick = 0; tick < dsp::test::kManyTicks; ++tick) {
        bench.step();
    }
}

/// Writes of the bus that go to the register holding the value.
// uses-cert: stamp GOLD 90DA-DC26-25E8-32DC
bool wrote(const dsp::fakes::FakeAdauBus& bus, std::uint16_t value)
{
    const Buffer wanted = registerBytes(value);
    return std::ranges::any_of(bus.writes(), [&wanted](const auto& write) {
        const auto at = dsp::registerOffset(write.address, write.data,
                                            dsp::test::kSerialByte50Address);
        return at && std::ranges::equal(
                         std::span{write.data}.subspan(*at, wanted.size()),
                         wanted);
    });
}

/// Writes of the bus before the one that starts the core.
// uses-cert: stamp GOLD D143-75CF-43DD-7685
std::span<const dsp::fakes::BusWrite> beforeCoreStart(
    const dsp::fakes::FakeAdauBus& bus)
{
    const Buffer run = registerBytes(1);
    const auto start = std::ranges::find_if(bus.writes(), [&run](auto& write) {
        return write.address == dsp::test::kStartCoreAddress
            && write.data == run;
    });
    return {bus.writes().begin(), start};
}

/// Checks a failed attempt and its cause.
// uses-cert: stamp GOLD FE21-13DC-C080-B496
void expectFailed(const dsp::DspService& service, dsp::DspError cause)
{
    EXPECT_EQ(service.state(), State::Failed);
    EXPECT_EQ(service.lastError(), cause);
}

/// One register value that must make the bring-up fail.
// uses-cert: stamp GOLD A1A4-A4E3-988F-33D7
struct BadRead {
    std::uint16_t address;
    std::uint16_t value;
    dsp::DspError cause;
};

/// Silent or wrong status values and the cause each one gives.
constexpr auto kBadReads = std::to_array<BadRead>({
    {dsp::test::kPllLockAddress, dsp::test::kSilentLow,
     dsp::DspError::PllNoLock},
    {dsp::test::kPllLockAddress, dsp::test::kSilentHigh,
     dsp::DspError::Unhealthy},
    {dsp::test::kCoreStatusAddress, dsp::test::kSilentLow,
     dsp::DspError::Unhealthy},
    {dsp::test::kCoreStatusAddress, dsp::test::kStoppedCore,
     dsp::DspError::CoreNotRunning},
    {dsp::test::kSerialByte50Address, dsp::test::kBoardSerialByte,
     dsp::DspError::OptionMismatch},
});

/// True for a call that drives nothing into the chip.
// uses-cert: stamp GOLD 06B0-5ECF-C04B-DA9E
bool isHarmless(const std::string& call)
{
    return call == "pins.releaseSelfBoot" || call == "pins.releaseAll"
        || call.starts_with("delay.wait");
}

/// Calls of a whole healthy bring-up.
// uses-cert: stamp GOLD B18E-9BC3-B59E-66A9
std::size_t bringUpCalls()
{
    Bench bench;
    bench.step();
    return bench.board.log.size();
}

/// Checks a bring-up cut off by the supply after this many calls.
// uses-cert: stamp GOLD D2DC-AC8C-6769-9546
void expectCutOff(std::size_t calls)
{
    Bench bench;
    bench.board.power.dropWhenLogReaches(bench.board.log, calls);
    bench.step();
    const dsp::fakes::CallLog& log = bench.board.log;
    EXPECT_EQ(bench.service.state(), State::AnalogOff) << calls;
    EXPECT_FALSE(bench.service.lastError()) << calls;
    EXPECT_TRUE(std::all_of(log.begin() + calls, log.end(), isHarmless))
        << calls;
    EXPECT_EQ(log.back(), "pins.releaseAll") << calls;
}

}  // namespace

/// Every state has its own health text.
// uses-cert: stamp GOLD 0597-D5C6-5B0C-227E
TEST(DspStateToken, NamesEveryState)
{
    EXPECT_EQ(dsp::stateToken(State::AnalogOff), dsp::test::kAnalogOffText);
    EXPECT_EQ(dsp::stateToken(State::Booting), dsp::test::kBootingText);
    EXPECT_EQ(dsp::stateToken(State::Loading), dsp::test::kLoadingText);
    EXPECT_EQ(dsp::stateToken(State::Running), dsp::test::kRunningText);
    EXPECT_EQ(dsp::stateToken(State::Failed), dsp::test::kFailedText);
}

/// With the analog supply off the pins are released and nothing else is done:
/// no pin is driven to a level and the bus stays quiet.
// uses-cert: stamp GOLD CFF5-08BB-509A-8D1F
TEST(DspService, StaysOffWithoutAnalogSupply)
{
    Bench bench;
    bench.board.power.switchOff();
    tickMany(bench);
    EXPECT_EQ(bench.service.state(), State::AnalogOff);
    EXPECT_FALSE(bench.service.lastError());
    EXPECT_EQ(bench.board.log,
              dsp::fakes::CallLog{"pins.releaseAll"});
}

/// Only a finished download of the firmware's image clears a foreign origin.
// uses-cert: stamp GOLD E9A0-C629-8E96-C953
TEST(DspService, ClearsAForeignOriginWithItsOwnDownload)
{
    Bench bench;
    bench.origin.markForeign();
    bench.serve(dsp::test::kPllLockAddress, dsp::test::kSilentLow);
    bench.step();
    EXPECT_EQ(bench.origin.origin(), dsp::ProgramOrigin::Foreign);
    bench.board.power.switchOff();
    bench.step();
    bench.board.power.switchOn();
    bench.serve(dsp::test::kPllLockAddress, dsp::test::kPllLocked);
    bench.step();
    EXPECT_EQ(bench.origin.origin(), dsp::ProgramOrigin::Firmware);
}

/// Supply on: SPI-mode start, download, checks, and then Running, once.
// uses-cert: stamp GOLD 0298-81E5-2ADE-2032
TEST(DspService, BringsTheChipUpOnce)
{
    Bench bench;
    bench.step();
    EXPECT_EQ(bench.service.state(), State::Running);
    EXPECT_FALSE(bench.service.lastError());
    const auto writes = bench.board.bus.writes().size();
    tickMany(bench);
    EXPECT_EQ(bench.board.bus.writes().size(), writes);
}

/// The pins come first, then the SPI toggles, and the status reads last.
// uses-cert: stamp GOLD A474-ED02-C968-1C60
TEST(DspService, KeepsTheOrderOfTheSequence)
{
    Bench bench;
    bench.step();
    const dsp::fakes::CallLog& log = bench.board.log;
    ASSERT_GT(log.size(), dsp::test::kFinalStatusReads);
    EXPECT_EQ(log.front(), "pins.holdSelfBootLow");
    const auto released = std::ranges::find(log, "pins.releaseReset");
    EXPECT_LT(released, std::ranges::find(log, "bus.write"));
    const std::span tail{log.end() - dsp::test::kFinalStatusReads,
                         log.end()};
    EXPECT_EQ(std::ranges::count(tail, "bus.read"),
              dsp::test::kFinalStatusReads);
}

/// Other tasks see Booting during the start and Loading during the load.
// uses-cert: stamp GOLD 11F8-8136-45DA-90FC
TEST(DspService, ShowsBootingThenLoading)
{
    Bench bench;
    bench.step();
    const auto& seen = bench.board.delay.seen();
    ASSERT_FALSE(seen.empty());
    EXPECT_EQ(seen.front(), State::Booting);
    EXPECT_EQ(seen.back(), State::Loading);
    EXPECT_TRUE(std::ranges::is_sorted(seen));
}

/// A bad status value ends in Failed with its cause.
// uses-cert: stamp GOLD 1FB1-B259-6AF0-113B
TEST(DspService, FailsWithTheCauseOfABadRead)
{
    for (const BadRead& bad : kBadReads) {
        Bench bench;
        bench.serve(bad.address, bad.value);
        bench.step();
        expectFailed(bench.service, bad.cause);
    }
}

/// An image that never sets the serial port is refused before any action.
// uses-cert: stamp GOLD B632-2B0F-2E11-D126
TEST(DspService, RefusesAnImageWithoutSerialByte)
{
    Bench bench{Buffer{dsp::test::kValidImage.begin(),
                       dsp::test::kValidImage.end()}};
    bench.step();
    expectFailed(bench.service, dsp::DspError::BadImage);
    EXPECT_TRUE(bench.board.log.empty());
}

/// A pin that fails ends the attempt before any download.
// uses-cert: stamp GOLD 4ECC-6160-9013-D3C1
TEST(DspService, FailsWhenAPinFails)
{
    Bench bench;
    bench.board.pins.failOn("pins.holdReset");
    bench.step();
    expectFailed(bench.service, dsp::DspError::Spi);
    EXPECT_TRUE(bench.board.bus.writes().empty());
}

/// No retry while the supply stays on.
// uses-cert: stamp GOLD 8C6C-57A3-1D0A-13D5
TEST(DspService, DoesNotRetryWhileSupplyStaysOn)
{
    Bench bench;
    bench.serve(dsp::test::kPllLockAddress, dsp::test::kSilentLow);
    bench.step();
    const auto actions = bench.board.log.size();
    bench.serve(dsp::test::kPllLockAddress, dsp::test::kPllLocked);
    tickMany(bench);
    expectFailed(bench.service, dsp::DspError::PllNoLock);
    EXPECT_EQ(bench.board.log.size(), actions);
}

/// Off and on again gives exactly one new attempt.
// uses-cert: stamp GOLD 6043-724E-88E2-67FB
TEST(DspService, RetriesOnceAfterAPowerCycle)
{
    Bench bench;
    bench.serve(dsp::test::kPllLockAddress, dsp::test::kSilentLow);
    bench.step();
    bench.board.power.switchOff();
    bench.step();
    EXPECT_EQ(bench.service.state(), State::AnalogOff);
    bench.serve(dsp::test::kPllLockAddress, dsp::test::kPllLocked);
    bench.board.power.switchOn();
    bench.step();
    EXPECT_EQ(bench.service.state(), State::Running);
    EXPECT_FALSE(bench.service.lastError());
}

/// Losing the supply while running goes back to AnalogOff; the only action is
/// the release of the pins, once.
// uses-cert: stamp GOLD 812B-CD40-F3AB-98BD
TEST(DspService, GoesOffWhenTheSupplyGoes)
{
    Bench bench;
    bench.step();
    const auto actions = bench.board.log.size();
    bench.board.power.switchOff();
    tickMany(bench);
    EXPECT_EQ(bench.service.state(), State::AnalogOff);
    ASSERT_EQ(bench.board.log.size(), actions + 1);
    EXPECT_EQ(bench.board.log.back(), "pins.releaseAll");
}

/// A failed attempt also ends with released pins when the supply goes.
// uses-cert: stamp GOLD C7F7-7448-162E-2479
TEST(DspService, ReleasesThePinsFromFailed)
{
    Bench bench;
    bench.serve(dsp::test::kPllLockAddress, dsp::test::kSilentLow);
    bench.step();
    const auto actions = bench.board.log.size();
    bench.board.power.switchOff();
    tickMany(bench);
    ASSERT_EQ(bench.board.log.size(), actions + 1);
    EXPECT_EQ(bench.board.log.back(), "pins.releaseAll");
}

/// Every new loss of the supply releases the pins again.
// uses-cert: stamp GOLD 7EDF-2B59-853C-9B96
TEST(DspService, ReleasesThePinsAtEveryTransition)
{
    Bench bench;
    bench.board.power.switchOff();
    tickMany(bench);
    bench.board.power.switchOn();
    bench.step();
    bench.board.power.switchOff();
    tickMany(bench);
    EXPECT_EQ(std::ranges::count(bench.board.log, "pins.releaseAll"), 2);
}

/// A release that fails is tried again at the next tick, until it works.
// uses-cert: stamp GOLD CF6E-C7C7-63F4-60D5
TEST(DspService, RetriesAFailedRelease)
{
    Bench bench;
    bench.board.power.switchOff();
    bench.board.pins.failOn("pins.releaseAll");
    bench.step();
    bench.step();
    bench.board.pins.failOn("");
    tickMany(bench);
    EXPECT_EQ(bench.board.log.size(), dsp::test::kReleaseAttempts);
}

/// Every step beats, whatever the state.
// uses-cert: stamp GOLD FAC5-8B7D-655B-69BF
TEST(DspService, CountsEveryStep)
{
    Bench bench;
    EXPECT_EQ(bench.service.heartbeat(), 0);
    bench.board.power.switchOff();
    tickMany(bench);
    bench.board.power.switchOn();
    tickMany(bench);
    EXPECT_EQ(bench.service.heartbeat(), dsp::test::kManyTicks * 2);
}

/// A core that stops is Suspect at the next check, then Lost: Failed with
/// CoreNotRunning, at most 600 ms after the last good sight.
// uses-cert: stamp GOLD A05B-C342-3651-5CDF
TEST(DspServiceCore, FailsWhenTheCoreStops)
{
    Bench bench;
    bench.step();
    bench.step();
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kStoppedCore);
    bench.stepAfter(dsp::kCoreCheckPeriod);
    EXPECT_EQ(bench.service.core().seen, dsp::CoreSeen::Suspect);
    EXPECT_EQ(bench.service.state(), State::Running);
    bench.stepAfter(dsp::kDspServicePeriod);
    bench.stepAfter(dsp::kDspServicePeriod);
    expectFailed(bench.service, dsp::DspError::CoreNotRunning);
    EXPECT_EQ(bench.service.core().seen, dsp::CoreSeen::Lost);
}

/// The core status is not read again before the period is over.
// uses-cert: stamp GOLD 74B3-12E1-6982-365B
TEST(DspServiceCore, DoesNotReadBeforeThePeriod)
{
    Bench bench;
    bench.step();
    bench.step();
    const auto actions = bench.board.log.size();
    bench.stepAfter(dsp::kCoreCheckPeriod - std::chrono::milliseconds{1});
    EXPECT_EQ(bench.board.log.size(), actions);
    bench.stepAfter(std::chrono::milliseconds{1});
    EXPECT_EQ(bench.board.log.size(), actions + 1);
}

/// The core of the real board is caught sleeping between two samples: the
/// start reaches Running and the supervision keeps seeing it run.
// uses-cert: stamp GOLD A0F0-7F34-E652-26A3
TEST(DspServiceCore, RunsWithASleepingCore)
{
    Bench bench;
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kSleepingCore);
    bench.step();
    EXPECT_EQ(bench.service.state(), State::Running);
    EXPECT_FALSE(bench.service.lastError());
    bench.step();
    bench.stepAfter(dsp::kCoreCheckPeriod);
    EXPECT_EQ(bench.service.core().seen, dsp::CoreSeen::Running);
}

/// The status carries the words of the start, then the one that lost the
/// core.
// uses-cert: stamp GOLD 919F-409D-6DC5-48AF
TEST(DspServiceCore, TellsTheWordsTheChipGave)
{
    Bench bench;
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kSleepingCore);
    bench.step();
    bench.step();
    EXPECT_EQ(bench.service.core().words.pll,
              dsp::PllLockWord{dsp::test::kPllLocked});
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kStoppedCore);
    bench.stepAfter(dsp::kCoreCheckPeriod);
    EXPECT_EQ(bench.service.core().words.status,
              dsp::CoreStatusWord{dsp::test::kStoppedCore});
}

/// A silent chip, a stopped core and a dead bus are never "running".
// uses-cert: stamp GOLD A3EA-E2C9-C7F8-53DB
TEST(DspServiceCore, NeverTakesASilentReadForRunning)
{
    for (const std::uint16_t word :
         {dsp::test::kSilentLow, dsp::test::kSilentHigh,
          dsp::test::kStoppedCore}) {
        Bench bench;
        bench.step();
        bench.step();
        bench.serve(dsp::test::kCoreStatusAddress, word);
        bench.stepAfter(dsp::kCoreCheckPeriod);
        EXPECT_NE(bench.service.core().seen, dsp::CoreSeen::Running) << word;
        EXPECT_FALSE(bench.service.core().value) << word;
    }
}

/// Failed stays until the supply has been off; a new start sees the core.
// uses-cert: stamp GOLD C359-36B0-6BFE-BA13
TEST(DspServiceCore, StaysLostUntilAPowerCycle)
{
    Bench bench;
    bench.step();
    bench.step();
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kStoppedCore);
    bench.stepAfter(dsp::kCoreCheckPeriod);
    tickMany(bench);
    bench.stepAfter(dsp::kDspServicePeriod);
    bench.stepAfter(dsp::kDspServicePeriod);
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kCoreRunning);
    bench.stepAfter(dsp::kCoreCheckPeriod);
    expectFailed(bench.service, dsp::DspError::CoreNotRunning);
    bench.board.power.switchOff();
    bench.step();
    EXPECT_EQ(bench.service.core().seen, dsp::CoreSeen::Unknown);
    bench.board.power.switchOn();
    bench.step();
    EXPECT_EQ(bench.service.core().seen, dsp::CoreSeen::Running);
}

/// With the option Off the serial port gets the slave value, never the
/// master value of the program.
// uses-cert: stamp GOLD 30CB-9F59-A151-EE9A
TEST(DspService, OptionOffWritesTheSlaveValue)
{
    Bench bench;
    bench.options.answer(dsp::Esp32I2s::Off);
    bench.serve(dsp::test::kSerialByte50Address,
                dsp::test::kBoardSerialByte);
    bench.step();
    EXPECT_EQ(bench.service.state(), State::Running);
    EXPECT_TRUE(wrote(bench.board.bus, dsp::test::kBoardSerialByte));
    EXPECT_FALSE(wrote(bench.board.bus, dsp::test::kExportSerialByte));
}

/// An unreadable option counts as Off.
// uses-cert: stamp GOLD A8CC-3328-4406-F3D2
TEST(DspService, UnreadableOptionCountsAsOff)
{
    Bench bench;
    bench.options.answer(std::unexpected(dsp::DspError::Unhealthy));
    bench.serve(dsp::test::kSerialByte50Address,
                dsp::test::kBoardSerialByte);
    bench.step();
    EXPECT_EQ(bench.service.state(), State::Running);
    EXPECT_FALSE(wrote(bench.board.bus, dsp::test::kExportSerialByte));
}

/// Wherever the supply goes during the start or the download, nothing is
/// driven afterwards, the pins float and the state is AnalogOff, not Failed.
// uses-cert: stamp GOLD FC03-4048-F160-0C5C
TEST(DspServiceSupplyLoss, StopsAtOnceAtEveryPointOfTheBringUp)
{
    const std::size_t calls = bringUpCalls();
    for (std::size_t done = 1; done <= calls; ++done) {
        expectCutOff(done);
    }
}

/// A new supply after a cut off bring-up starts the chip again.
// uses-cert: stamp GOLD 0371-2161-2468-C627
TEST(DspServiceSupplyLoss, StartsAgainWhenTheSupplyReturns)
{
    Bench bench;
    bench.board.power.dropWhenLogReaches(bench.board.log,
                                         bringUpCalls() / 2);
    bench.step();
    bench.step();
    bench.board.power.switchOn();
    bench.step();
    EXPECT_EQ(bench.service.state(), State::Running);
}

/// The program starts muted: the one word each master volume cell gets
/// before the core starts is silence, and the chip reads back as silent.
// uses-cert: stamp GOLD 5B5B-6A07-65CF-10B8
TEST(DspService, StartsTheCoreWithTheVolumeSilent)
{
    Bench bench;
    bench.step();
    ASSERT_EQ(bench.service.state(), State::Running);
    const auto sent = beforeCoreStart(bench.board.bus);
    ASSERT_LT(sent.size(), bench.board.bus.writes().size());
    const auto silent = dsp::cellBytes(dsp::test::kSilenceWord);
    const std::vector<Buffer> once{{silent.begin(), silent.end()}};
    for (const std::uint16_t cell :
         {dsp::test::kMasterVolLeftCellV6, dsp::test::kMasterVolRightCellV6}) {
        const auto words = sentToCell(sent, cell);
        ASSERT_EQ(words, once) << cell;
        bench.board.bus.preload(cell, words.front());
    }
    const auto held = dsp::readMasterVolume(bench.board.bus);
    ASSERT_TRUE(held);
    EXPECT_EQ(held->leftDb, dsp::kSilenceVolumeDb);
    EXPECT_EQ(held->rightDb, dsp::kSilenceVolumeDb);
}
