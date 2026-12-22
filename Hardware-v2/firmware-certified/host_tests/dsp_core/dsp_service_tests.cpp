// uses-cert: stamp-file GOLD 6409-7FE1-76AE-FC2A
/// @file
/// Host tests of the DSP service: one cooperative step at a time, with the
/// real boot, loader and committed program on fake ports.

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <fstream>
#include <iterator>
#include <span>
#include <vector>

#include "dsp/dsp_service.hpp"
#include "dsp/register_span.hpp"
#include "dsp_test_constants.hpp"
#include "fakes.hpp"

namespace {

using Buffer = std::vector<std::uint8_t>;
using State = dsp::DspState;

/// The bytes of a register value, high byte first.
// uses-cert: stamp GOLD EE1E-6FA1-6B11-F624
Buffer registerBytes(std::uint16_t value)
{
    return {static_cast<std::uint8_t>(value >> dsp::kByteBits),
            static_cast<std::uint8_t>(value & dsp::kByteMask)};
}

/// The committed image of program v5.
// uses-cert: stamp GOLD 2CCF-091B-BB35-F125
Buffer committedImage()
{
    std::ifstream file{DSP_PROGRAM_V5_PATH, std::ios::binary};
    return {std::istreambuf_iterator<char>{file}, {}};
}

/// Delay that also notes the state of the service at each wait.
// uses-cert: stamp GOLD F0F6-6134-2698-5A92
class ProbeDelay : public dsp::fakes::FakeDelay {
public:
    using FakeDelay::FakeDelay;

    /// Looks at this service from now on.
    // uses-cert: stamp GOLD 0CBE-44A8-923D-63DA
    void watch(const dsp::DspService& service) { service_ = &service; }

    /// Records the wait and the state seen during it.
    // uses-cert: stamp GOLD AB4A-E609-BBEC-5FE7
    void waitMs(std::uint32_t milliseconds) override
    {
        FakeDelay::waitMs(milliseconds);
        if (service_ != nullptr) {
            seen_.push_back(service_->state());
        }
    }

    /// The states seen, in order.
    // uses-cert: stamp GOLD 6547-B51A-91B0-9F8F
    [[nodiscard]] const std::vector<State>& seen() const { return seen_; }

private:
    const dsp::DspService* service_ = nullptr;
    std::vector<State> seen_;
};

/// The fake hardware.
// uses-cert: stamp GOLD B592-DF18-5243-31EA
struct Board {
    dsp::fakes::CallLog log;
    dsp::fakes::FakeDspPins pins{log};
    ProbeDelay delay{log};
    dsp::fakes::FakeAnalogPower power;
    dsp::fakes::FakeAdauBus bus{log};
    dsp::AdauRegisters registers{bus};
};

/// The service with the real boot and loader, over an image.
// uses-cert: stamp GOLD 47E4-9236-9F46-5404
struct Bench {
    // uses-cert: stamp GOLD FB8F-2CDE-8314-20F6
    explicit Bench(Buffer source = committedImage())
        : bytes(std::move(source))
    {
        serve(dsp::test::kPllLockAddress, dsp::test::kPllLocked);
        serve(dsp::test::kCoreStatusAddress, dsp::test::kCoreRunning);
        serve(dsp::test::kSerialByte50Address,
              dsp::test::kExportSerialByte);
        board.delay.watch(service);
    }

    /// Forces the value of a register of the chip.
    // uses-cert: stamp GOLD A688-14F3-19F8-DE98
    void serve(std::uint16_t address, std::uint16_t value)
    {
        board.bus.serve(address, registerBytes(value));
    }

    Board board;
    dsp::fakes::FakeBoardOptions options;
    Buffer bytes;
    dsp::ProgramImage image{*dsp::ProgramImage::parse(bytes)};
    dsp::AdauBoot boot{board.registers,
                       {board.pins, board.delay, board.power}};
    dsp::ProgramLoader loader{board.bus, board.delay};
    dsp::DspService service{{board.power, boot, loader, image, options,
                             board.registers, board.pins}};
};

/// Steps the service many times.
// uses-cert: stamp GOLD B3DC-9D3C-EA6E-2563
void tickMany(dsp::DspService& service)
{
    for (std::uint32_t tick = 0; tick < dsp::test::kManyTicks; ++tick) {
        service.step();
    }
}

/// Writes of the bus that go to the register holding the value.
// uses-cert: stamp GOLD 950B-D81F-FCC0-F12B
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

/// Checks a failed attempt and its cause.
// uses-cert: stamp GOLD 7C4E-C151-69F9-E87B
void expectFailed(const dsp::DspService& service, dsp::DspError cause)
{
    EXPECT_EQ(service.state(), State::Failed);
    EXPECT_EQ(service.lastError(), cause);
    EXPECT_FALSE(service.running());
}

/// One register value that must make the bring-up fail.
// uses-cert: stamp GOLD EF13-9D8F-042B-5EFB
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

}  // namespace

/// Every state has its own health text.
// uses-cert: stamp GOLD D7E1-5370-02E6-D526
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
// uses-cert: stamp GOLD 04AC-B0C2-DA1A-F85A
TEST(DspService, StaysOffWithoutAnalogSupply)
{
    Bench bench;
    bench.board.power.switchOff();
    tickMany(bench.service);
    EXPECT_EQ(bench.service.state(), State::AnalogOff);
    EXPECT_FALSE(bench.service.running());
    EXPECT_FALSE(bench.service.lastError());
    EXPECT_EQ(bench.board.log,
              dsp::fakes::CallLog{"pins.releaseAll"});
}

/// Supply on: SPI-mode start, download, checks, and then Running, once.
// uses-cert: stamp GOLD F912-0541-FE83-76B2
TEST(DspService, BringsTheChipUpOnce)
{
    Bench bench;
    bench.service.step();
    EXPECT_EQ(bench.service.state(), State::Running);
    EXPECT_TRUE(bench.service.running());
    EXPECT_FALSE(bench.service.lastError());
    const auto writes = bench.board.bus.writes().size();
    tickMany(bench.service);
    EXPECT_EQ(bench.board.bus.writes().size(), writes);
}

/// The pins come first, then the SPI toggles, and the status reads last.
// uses-cert: stamp GOLD 264F-B665-3AAF-56AC
TEST(DspService, KeepsTheOrderOfTheSequence)
{
    Bench bench;
    bench.service.step();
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
// uses-cert: stamp GOLD BB5B-442B-955E-02D7
TEST(DspService, ShowsBootingThenLoading)
{
    Bench bench;
    bench.service.step();
    const auto& seen = bench.board.delay.seen();
    ASSERT_FALSE(seen.empty());
    EXPECT_EQ(seen.front(), State::Booting);
    EXPECT_EQ(seen.back(), State::Loading);
    EXPECT_TRUE(std::ranges::is_sorted(seen));
}

/// A bad status value ends in Failed with its cause.
// uses-cert: stamp GOLD 578B-49AF-CC7A-3EF8
TEST(DspService, FailsWithTheCauseOfABadRead)
{
    for (const BadRead& bad : kBadReads) {
        Bench bench;
        bench.serve(bad.address, bad.value);
        bench.service.step();
        expectFailed(bench.service, bad.cause);
    }
}

/// An image that never sets the serial port is refused before any action.
// uses-cert: stamp GOLD C983-41C1-4281-E9FB
TEST(DspService, RefusesAnImageWithoutSerialByte)
{
    Bench bench{Buffer{dsp::test::kValidImage.begin(),
                       dsp::test::kValidImage.end()}};
    bench.service.step();
    expectFailed(bench.service, dsp::DspError::BadImage);
    EXPECT_TRUE(bench.board.log.empty());
}

/// A pin that fails ends the attempt before any download.
// uses-cert: stamp GOLD 8B6F-CA85-EC99-AF57
TEST(DspService, FailsWhenAPinFails)
{
    Bench bench;
    bench.board.pins.failOn("pins.holdReset");
    bench.service.step();
    expectFailed(bench.service, dsp::DspError::Spi);
    EXPECT_TRUE(bench.board.bus.writes().empty());
}

/// No retry while the supply stays on.
// uses-cert: stamp GOLD 78CB-E30F-2410-43E1
TEST(DspService, DoesNotRetryWhileSupplyStaysOn)
{
    Bench bench;
    bench.serve(dsp::test::kPllLockAddress, dsp::test::kSilentLow);
    bench.service.step();
    const auto actions = bench.board.log.size();
    bench.serve(dsp::test::kPllLockAddress, dsp::test::kPllLocked);
    tickMany(bench.service);
    expectFailed(bench.service, dsp::DspError::PllNoLock);
    EXPECT_EQ(bench.board.log.size(), actions);
}

/// Off and on again gives exactly one new attempt.
// uses-cert: stamp GOLD C4AB-4230-ECB5-8F15
TEST(DspService, RetriesOnceAfterAPowerCycle)
{
    Bench bench;
    bench.serve(dsp::test::kPllLockAddress, dsp::test::kSilentLow);
    bench.service.step();
    bench.board.power.switchOff();
    bench.service.step();
    EXPECT_EQ(bench.service.state(), State::AnalogOff);
    bench.serve(dsp::test::kPllLockAddress, dsp::test::kPllLocked);
    bench.board.power.switchOn();
    bench.service.step();
    EXPECT_EQ(bench.service.state(), State::Running);
    EXPECT_FALSE(bench.service.lastError());
}

/// Losing the supply while running goes back to AnalogOff; the only action is
/// the release of the pins, once.
// uses-cert: stamp GOLD D079-B78E-4435-4933
TEST(DspService, GoesOffWhenTheSupplyGoes)
{
    Bench bench;
    bench.service.step();
    const auto actions = bench.board.log.size();
    bench.board.power.switchOff();
    EXPECT_FALSE(bench.service.running());
    tickMany(bench.service);
    EXPECT_EQ(bench.service.state(), State::AnalogOff);
    ASSERT_EQ(bench.board.log.size(), actions + 1);
    EXPECT_EQ(bench.board.log.back(), "pins.releaseAll");
}

/// A failed attempt also ends with released pins when the supply goes.
// uses-cert: stamp GOLD C15E-9166-0227-5F72
TEST(DspService, ReleasesThePinsFromFailed)
{
    Bench bench;
    bench.serve(dsp::test::kPllLockAddress, dsp::test::kSilentLow);
    bench.service.step();
    const auto actions = bench.board.log.size();
    bench.board.power.switchOff();
    tickMany(bench.service);
    ASSERT_EQ(bench.board.log.size(), actions + 1);
    EXPECT_EQ(bench.board.log.back(), "pins.releaseAll");
}

/// Every new loss of the supply releases the pins again.
// uses-cert: stamp GOLD 5C82-4ECD-DF13-3B18
TEST(DspService, ReleasesThePinsAtEveryTransition)
{
    Bench bench;
    bench.board.power.switchOff();
    tickMany(bench.service);
    bench.board.power.switchOn();
    bench.service.step();
    bench.board.power.switchOff();
    tickMany(bench.service);
    EXPECT_EQ(std::ranges::count(bench.board.log, "pins.releaseAll"), 2);
}

/// A release that fails is tried again at the next tick, until it works.
// uses-cert: stamp GOLD A1C8-A4E4-80D6-3F0D
TEST(DspService, RetriesAFailedRelease)
{
    Bench bench;
    bench.board.power.switchOff();
    bench.board.pins.failOn("pins.releaseAll");
    bench.service.step();
    bench.service.step();
    bench.board.pins.failOn("");
    tickMany(bench.service);
    EXPECT_EQ(bench.board.log.size(), dsp::test::kReleaseAttempts);
}

/// Every step beats, whatever the state.
// uses-cert: stamp GOLD 20A3-C4A7-BEE4-42DE
TEST(DspService, CountsEveryStep)
{
    Bench bench;
    EXPECT_EQ(bench.service.heartbeat(), 0);
    bench.board.power.switchOff();
    tickMany(bench.service);
    bench.board.power.switchOn();
    tickMany(bench.service);
    EXPECT_EQ(bench.service.heartbeat(), dsp::test::kManyTicks * 2);
}

/// The state alone never says that the core runs.
// uses-cert: stamp GOLD C47E-59EF-6973-A67A
TEST(DspService, RunningNeedsAHealthyCoreRead)
{
    Bench bench;
    bench.service.step();
    bench.serve(dsp::test::kCoreStatusAddress, dsp::test::kSilentHigh);
    const dsp::IDspRunState& view = bench.service;
    EXPECT_FALSE(view.running());
    EXPECT_EQ(bench.service.state(), State::Running);
}

/// With the option Off the serial port gets the slave value, never the
/// master value of the program.
// uses-cert: stamp GOLD 658C-871F-0F48-774B
TEST(DspService, OptionOffWritesTheSlaveValue)
{
    Bench bench;
    bench.options.answer(dsp::Esp32I2s::Off);
    bench.serve(dsp::test::kSerialByte50Address,
                dsp::test::kBoardSerialByte);
    bench.service.step();
    EXPECT_EQ(bench.service.state(), State::Running);
    EXPECT_TRUE(wrote(bench.board.bus, dsp::test::kBoardSerialByte));
    EXPECT_FALSE(wrote(bench.board.bus, dsp::test::kExportSerialByte));
}

/// An unreadable option counts as Off.
// uses-cert: stamp GOLD 5ED4-28E8-95C9-6F3C
TEST(DspService, UnreadableOptionCountsAsOff)
{
    Bench bench;
    bench.options.answer(std::unexpected(dsp::DspError::Unhealthy));
    bench.serve(dsp::test::kSerialByte50Address,
                dsp::test::kBoardSerialByte);
    bench.service.step();
    EXPECT_EQ(bench.service.state(), State::Running);
    EXPECT_FALSE(wrote(bench.board.bus, dsp::test::kExportSerialByte));
}
