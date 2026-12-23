// uses-cert: stamp-file GOLD ED10-66AB-4167-0052
/// @file
/// Host tests of the DSP program download: synthetic images and the real one.

#include <gtest/gtest.h>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <optional>
#include <span>
#include <vector>

#include "dsp/audio_constants.hpp"
#include "dsp/program_loader.hpp"
#include "dsp/safeload.hpp"
#include "core_status_test_constants.hpp"
#include "dsp_test_constants.hpp"
#include "fakes.hpp"

namespace {

using Buffer = std::vector<std::uint8_t>;
using Outcome = std::expected<void, dsp::DspError>;
using Override = std::optional<dsp::RegisterOverride>;

/// One record of a synthetic image.
// uses-cert: stamp GOLD D4A0-360D-EF7D-BE44
struct Step {
    /// Write or delay.
    std::uint8_t kind;
    /// Target address.
    std::uint16_t address;
    /// Data of the record.
    Buffer data;
};

/// A write record.
// uses-cert: stamp GOLD F525-39B0-EECE-FF53
Step writeOf(std::uint16_t address, std::span<const std::uint8_t> data)
{
    return {dsp::kImageKindWrite, address, {data.begin(), data.end()}};
}

/// A delay record.
// uses-cert: stamp GOLD B72E-1EF6-50B7-6020
Step delayOf()
{
    return {dsp::kImageKindDelay, dsp::kDelayAddress,
            {dsp::test::kDelayCount.begin(), dsp::test::kDelayCount.end()}};
}

/// Bytes that differ from one block to the next.
// uses-cert: stamp GOLD F1BE-AC13-EBB3-8BAA
Buffer pattern(std::size_t size)
{
    Buffer bytes(size);
    for (std::size_t i = 0; i < size; ++i) {
        bytes[i] = static_cast<std::uint8_t>(i % dsp::test::kPatternPeriod);
    }
    return bytes;
}

/// Appends a 16-bit number, high byte first.
// uses-cert: stamp GOLD B4AC-7557-DCBB-BFF6
void put16(Buffer& out, std::size_t value)
{
    out.push_back(static_cast<std::uint8_t>(value >> dsp::kByteBits));
    out.push_back(static_cast<std::uint8_t>(value & dsp::kByteMask));
}

/// The image holding the steps, in the committed format.
// uses-cert: stamp GOLD EBBB-2F83-8F2A-6699
Buffer imageOf(const std::vector<Step>& steps)
{
    Buffer image{dsp::kImageMagic.begin(), dsp::kImageMagic.end()};
    image.push_back(dsp::kImageVersion);
    put16(image, steps.size());
    for (const Step& step : steps) {
        image.push_back(step.kind);
        put16(image, step.address);
        put16(image, step.data.size());
        image.insert(image.end(), step.data.begin(), step.data.end());
    }
    return image;
}

/// The bytes of a register value.
// uses-cert: stamp GOLD 9D0B-60A4-F02A-F1C4
Buffer registerBytes(std::uint16_t value)
{
    Buffer bytes;
    put16(bytes, value);
    return bytes;
}

/// The committed image of program v5.
// uses-cert: stamp GOLD 9BFA-8372-231E-B3DB
Buffer committedImage()
{
    std::ifstream file{DSP_PROGRAM_V5_PATH, std::ios::binary};
    return {std::istreambuf_iterator<char>{file}, {}};
}

/// A loader on fakes whose chip reports a locked PLL and a running core.
// uses-cert: stamp GOLD F60F-9F6A-06ED-05BF
class ProgramLoaderTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 8880-39F9-AF7E-0E26
    ProgramLoaderTest()
    {
        answer(dsp::test::kPllLockAddress, dsp::test::kPllLocked);
        answer(dsp::test::kCoreStatusAddress, dsp::test::kCoreRunning);
    }

    /// Forces the value of a status register.
    // uses-cert: stamp GOLD 278B-1488-918D-6757
    void answer(std::uint16_t address, std::uint16_t value)
    {
        bus_.serve(address, registerBytes(value));
    }

    /// Parses the bytes and downloads them.
    // uses-cert: stamp GOLD 26A6-D015-CCBF-2308
    Outcome load(const Buffer& bytes, Override replacement = std::nullopt)
    {
        const auto image = dsp::ProgramImage::parse(bytes);
        if (!image) {
            return std::unexpected(image.error());
        }
        dsp::ProgramLoader loader{bus_, delay_};
        return loader.load(*image, {replacement});
    }

    /// Checks address and data of one write.
    // uses-cert: stamp GOLD 61EA-3D73-0D6F-8772
    void expectWrite(std::size_t index, std::uint16_t address,
                     std::span<const std::uint8_t> data) const
    {
        ASSERT_LT(index, bus_.writes().size());
        EXPECT_EQ(bus_.writes()[index].address, address);
        EXPECT_TRUE(std::ranges::equal(bus_.writes()[index].data, data));
    }

    dsp::fakes::CallLog log_;
    dsp::fakes::ScriptedCoreBus bus_{log_};
    dsp::fakes::FakeDelay delay_{log_};
};

/// Reads of the bus noted in the log.
// uses-cert: stamp GOLD 9022-B786-DFCA-8851
std::size_t readsIn(const dsp::fakes::CallLog& log)
{
    return static_cast<std::size_t>(std::ranges::count(log, "bus.read"));
}

/// Waits of the status poll noted in the log.
// uses-cert: stamp GOLD 9269-A4E1-7EDE-049D
std::size_t pollWaitsIn(const dsp::fakes::CallLog& log)
{
    const std::string wait =
        "delay.wait " + std::to_string(dsp::test::kCorePollMs);
    return static_cast<std::size_t>(std::ranges::count(log, wait));
}

/// The board value of SERIAL_BYTE_5_0.
constexpr dsp::RegisterOverride kBoardOverride{
    dsp::test::kSerialByte50Address, dsp::test::kBoardSerialByte};

/// The second and the fourth cell of a write at DM1.
constexpr dsp::CellOverride kInnerCells{
    {dsp::test::kDm1Address + 1, dsp::test::kDm1Address + 1 + 2},
    dsp::ParamWord{dsp::test::kSilenceWord}};

/// The bytes of all writes, one after the other.
// uses-cert: stamp GOLD 324B-E39A-CB06-AD17
Buffer sentBytes(const dsp::fakes::FakeAdauBus& bus)
{
    Buffer all;
    for (const auto& write : bus.writes()) {
        all.insert(all.end(), write.data.begin(), write.data.end());
    }
    return all;
}

/// The bytes of all write records, one after the other.
// uses-cert: stamp GOLD 6259-076A-665C-0256
Buffer imageBytes(const dsp::ProgramImage& image)
{
    Buffer all;
    for (const auto& record : image.records()) {
        if (record.kind == dsp::RecordKind::Write) {
            all.insert(all.end(), record.data.begin(), record.data.end());
        }
    }
    return all;
}

/// True when some write puts the value into the register.
// uses-cert: stamp GOLD 4FAB-8467-8967-B15D
bool sentToRegister(const dsp::fakes::FakeAdauBus& bus,
                    std::uint16_t address, std::uint16_t value)
{
    return std::ranges::any_of(bus.writes(), [&](const auto& write) {
        return write.address == address && write.data == registerBytes(value);
    });
}

}  // namespace

/// Memory is cut into blocks of 4080 bytes, 1020 words apart.
// uses-cert: stamp GOLD 85BA-EAA1-D66D-0911
TEST_F(ProgramLoaderTest, SplitsMemoryIntoBlocks)
{
    const Buffer data = pattern(dsp::test::kLongMemoryBytes);
    ASSERT_TRUE(load(imageOf({writeOf(dsp::test::kDm1Address, data)})));
    const std::span all{data};
    const auto block = dsp::test::kBlockMaxBytes;
    expectWrite(0, dsp::test::kDm1Address, all.first(block));
    expectWrite(1, dsp::test::kSecondMemoryBlock, all.subspan(block, block));
    expectWrite(2, dsp::test::kThirdMemoryBlock,
                all.last(dsp::test::kTailBytes));
    EXPECT_EQ(sentBytes(bus_), data);
}

/// Registers hold 2 bytes per address, so blocks are 2040 addresses apart.
// uses-cert: stamp GOLD A58D-F0BD-1536-FB96
TEST_F(ProgramLoaderTest, SplitsRegistersByRegisterWords)
{
    const Buffer data = pattern(dsp::test::kLongRegisterBytes);
    ASSERT_TRUE(
        load(imageOf({writeOf(dsp::test::kPllCtrl0Address, data)})));
    const std::span all{data};
    expectWrite(0, dsp::test::kPllCtrl0Address,
                all.first(dsp::test::kBlockMaxBytes));
    expectWrite(1, dsp::test::kSecondRegisterBlock,
                all.last(dsp::test::kRegisterTailBytes));
}

/// A block that reads back differently stops the download at once.
// uses-cert: stamp GOLD 08EA-163C-664F-843B
TEST_F(ProgramLoaderTest, ReadBackMismatchStops)
{
    bus_.corrupt(dsp::test::kDm1Address);
    const Outcome done = load(
        imageOf({writeOf(dsp::test::kDm1Address, dsp::test::kMemoryWord),
                 writeOf(dsp::test::kProgramFirstAddress,
                         dsp::test::kMemoryWord)}));
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::Download);
    EXPECT_EQ(bus_.writes().size(), 1);
}

/// Memory is read back; registers are not, only the two status reads remain.
// uses-cert: stamp GOLD 72A7-37B7-F103-8840
TEST_F(ProgramLoaderTest, ReadsBackMemoryOnly)
{
    ASSERT_TRUE(load(imageOf(
        {writeOf(dsp::test::kSerialByte50Address,
                 dsp::test::kExportSerialBytes),
         writeOf(dsp::test::kDm1Address, dsp::test::kMemoryWord)})));
    const dsp::fakes::CallLog expected{
        "bus.write", "bus.write", "bus.read", "bus.read", "bus.read"};
    EXPECT_EQ(log_, expected);
}

/// A delay record waits 11 ms, whatever its count says.
// uses-cert: stamp GOLD 69FE-10B3-B2CA-2CB0
TEST_F(ProgramLoaderTest, DelayRecordWaitsElevenMs)
{
    ASSERT_TRUE(load(imageOf({delayOf()})));
    ASSERT_FALSE(log_.empty());
    EXPECT_EQ(log_.front(),
              "delay.wait " + std::to_string(dsp::test::kExportDelayMs));
    EXPECT_TRUE(bus_.writes().empty());
}

/// A silent chip or a wrong PLL value is never a success.
// uses-cert: stamp GOLD 415D-353A-AF76-C038
TEST_F(ProgramLoaderTest, RefusesEveryBadPllValue)
{
    for (const std::uint16_t value : dsp::test::kBadPllValues) {
        answer(dsp::test::kPllLockAddress, value);
        EXPECT_FALSE(load(imageOf({delayOf()}))) << value;
    }
}

/// A core that reads silent or stopped is never a success.
// uses-cert: stamp GOLD 91E4-A7AD-0E3B-AF84
TEST_F(ProgramLoaderTest, RefusesACoreThatDoesNotRun)
{
    answer(dsp::test::kCoreStatusAddress, dsp::test::kSilentLow);
    EXPECT_FALSE(load(imageOf({delayOf()})));
    answer(dsp::test::kCoreStatusAddress, dsp::test::kStoppedCore);
    const Outcome done = load(imageOf({delayOf()}));
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::CoreNotRunning);
}

/// The chip sleeps between two samples: the legacy driver takes that, and a
/// brief stall, as running, so the download succeeds.
// uses-cert: stamp GOLD 7F2F-BBA9-475A-ED82
TEST_F(ProgramLoaderTest, AcceptsEveryStateOfARunningCore)
{
    for (const std::uint16_t word : dsp::test::kRunningCoreWords) {
        answer(dsp::test::kCoreStatusAddress, word);
        const Outcome done = load(imageOf({delayOf()}));
        EXPECT_TRUE(done) << word;
    }
}

/// The chip gets 1 ms after each write that starts or stops its core, as
/// the legacy driver gives it: the status is read only after that.
// uses-cert: stamp GOLD 9A25-78A5-2EF1-C933
TEST_F(ProgramLoaderTest, WaitsAfterEachCoreRegister)
{
    ASSERT_TRUE(load(imageOf(
        {writeOf(dsp::test::kHibernateAddress, dsp::test::kRegisterWord),
         writeOf(dsp::test::kStartCoreAddress, dsp::test::kRegisterWord),
         writeOf(dsp::test::kHibernateAddress, dsp::test::kRegisterWord)})));
    const std::string wait =
        "delay.wait " + std::to_string(dsp::test::kCoreSettleMs);
    const dsp::fakes::CallLog expected{
        "bus.write", wait, "bus.write", wait, "bus.write", wait,
        "bus.read",  "bus.read"};
    EXPECT_EQ(log_, expected);
}

/// The words that judged the start are kept; a PLL that is not locked ends
/// the start before the core status is read.
// uses-cert: stamp GOLD 828B-D7E0-36ED-E761
TEST_F(ProgramLoaderTest, KeepsTheWordsOfTheStart)
{
    const Buffer bytes = imageOf({delayOf()});
    const auto image = dsp::ProgramImage::parse(bytes);
    ASSERT_TRUE(image);
    dsp::ProgramLoader loader{bus_, delay_};
    answer(dsp::test::kCoreStatusAddress, dsp::test::kStoppedCore);
    EXPECT_FALSE(loader.load(*image, {}));
    EXPECT_EQ(loader.startWords().status,
              dsp::CoreStatusWord{dsp::test::kStoppedCore});
    EXPECT_EQ(loader.startWords().pll,
              dsp::PllLockWord{dsp::test::kPllLocked});
    answer(dsp::test::kPllLockAddress, dsp::test::kSilentLow);
    EXPECT_FALSE(loader.load(*image, {}));
    EXPECT_FALSE(loader.startWords().status);
    EXPECT_EQ(loader.startWords().pll,
              dsp::PllLockWord{dsp::test::kSilentLow});
}

/// A failed write stops the download and is returned.
// uses-cert: stamp GOLD BDC6-90FD-30A8-1AC8
TEST_F(ProgramLoaderTest, WriteErrorStops)
{
    bus_.failOnCall(dsp::test::kFirstCall);
    const Outcome done = load(
        imageOf({writeOf(dsp::test::kDm1Address, dsp::test::kMemoryWord),
                 delayOf()}));
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::Spi);
    EXPECT_EQ(log_, dsp::fakes::CallLog{"bus.write"});
}

/// A failed read-back keeps its own cause.
// uses-cert: stamp GOLD 0E8B-91AA-2501-4B59
TEST_F(ProgramLoaderTest, ReadBackErrorIsReturned)
{
    bus_.failOnCall(dsp::test::kSecondCall);
    const Outcome done = load(
        imageOf({writeOf(dsp::test::kDm1Address, dsp::test::kMemoryWord)}));
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::Spi);
}

/// A failed status read keeps its own cause.
// uses-cert: stamp GOLD 979E-9531-E71A-CE02
TEST_F(ProgramLoaderTest, StatusReadErrorIsReturned)
{
    bus_.failOnCall(dsp::test::kFirstCall);
    const Outcome done = load(imageOf({delayOf()}));
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::Spi);
}

/// The override is sent in place of the value of the image.
// uses-cert: stamp GOLD 9E95-7E9A-A1BF-09BD
TEST_F(ProgramLoaderTest, OverrideReplacesTheValue)
{
    ASSERT_TRUE(load(imageOf({writeOf(dsp::test::kSerialByte50Address,
                                      dsp::test::kExportSerialBytes)}),
                     kBoardOverride));
    ASSERT_EQ(bus_.writes().size(), 1);
    expectWrite(0, dsp::test::kSerialByte50Address,
                dsp::test::kBoardSerialBytes);
}

/// Inside a longer register write only the named register changes.
// uses-cert: stamp GOLD 2FEA-AC14-1708-F762
TEST_F(ProgramLoaderTest, OverrideInsideALongerWrite)
{
    ASSERT_TRUE(load(imageOf({writeOf(dsp::test::kBeforeSerialByte,
                                      dsp::test::kThreeRegisters)}),
                     kBoardOverride));
    expectWrite(0, dsp::test::kBeforeSerialByte,
                dsp::test::kPatchedRegisters);
}

/// Without an override the value of the image is written.
// uses-cert: stamp GOLD A6EE-FA61-590D-BEA6
TEST_F(ProgramLoaderTest, WithoutOverrideTheOriginalIsWritten)
{
    ASSERT_TRUE(load(imageOf({writeOf(dsp::test::kSerialByte50Address,
                                      dsp::test::kExportSerialBytes)})));
    expectWrite(0, dsp::test::kSerialByte50Address,
                dsp::test::kExportSerialBytes);
}

/// The committed program loads, and only its bytes reach the bus.
// uses-cert: stamp GOLD F01B-7C56-B474-11D1
TEST_F(ProgramLoaderTest, LoadsTheCommittedProgram)
{
    const Buffer bytes = committedImage();
    ASSERT_TRUE(load(bytes));
    const auto image = dsp::ProgramImage::parse(bytes);
    ASSERT_TRUE(image);
    EXPECT_EQ(sentBytes(bus_), imageBytes(*image));
    EXPECT_TRUE(sentToRegister(bus_, dsp::test::kSerialByte50Address,
                               dsp::test::kExportSerialByte));
}

/// With the board override the export value never reaches the register.
// uses-cert: stamp GOLD 2846-8545-ADDB-6CD1
TEST_F(ProgramLoaderTest, CommittedProgramTakesTheBoardValue)
{
    ASSERT_TRUE(load(committedImage(), kBoardOverride));
    EXPECT_FALSE(sentToRegister(bus_, dsp::test::kSerialByte50Address,
                                dsp::test::kExportSerialByte));
    EXPECT_TRUE(sentToRegister(bus_, dsp::test::kSerialByte50Address,
                               dsp::test::kBoardSerialByte));
}

/// Both cells of a pair take the new word; the cells around them keep theirs.
// uses-cert: stamp GOLD EDF3-9230-7CD0-95B3
TEST_F(ProgramLoaderTest, CellOverrideReplacesOnlyItsCells)
{
    const Buffer data = pattern(dsp::test::kFourCellBytes);
    const Buffer bytes = imageOf({writeOf(dsp::test::kDm1Address, data)});
    const auto image = dsp::ProgramImage::parse(bytes);
    ASSERT_TRUE(image);
    dsp::ProgramLoader loader{bus_, delay_};
    ASSERT_TRUE(loader.load(*image, {std::nullopt, kInnerCells}));
    Buffer expected = data;
    std::ranges::copy(dsp::cellBytes(dsp::test::kSilenceWord),
                      expected.begin() + dsp::kCellBytes);
    std::ranges::copy(dsp::cellBytes(dsp::test::kSilenceWord),
                      expected.end() - dsp::kCellBytes);
    expectWrite(0, dsp::test::kDm1Address, expected);
}

/// An image that does not write both cells cannot take the override.
// uses-cert: stamp GOLD 0D81-F870-5934-9B14
TEST_F(ProgramLoaderTest, RefusesAnImageThatMissesACell)
{
    const Buffer bytes = imageOf({writeOf(
        dsp::test::kDm1Address, pattern(dsp::test::kFourCellBytes))});
    const auto image = dsp::ProgramImage::parse(bytes);
    ASSERT_TRUE(image);
    EXPECT_TRUE(dsp::checkImageSetsCells(*image, kInnerCells.cells));
    const auto missing =
        dsp::checkImageSetsCells(*image, dsp::kStartSilent.cells);
    ASSERT_FALSE(missing);
    EXPECT_EQ(missing.error(), dsp::DspError::BadImage);
}

/// A core not started yet at the first read is read again each 1 ms.
// uses-cert: stamp GOLD 0961-23FE-B590-299A
TEST_F(ProgramLoaderTest, WaitsForACoreThatStartsLate)
{
    bus_.serveCoreInTurn(dsp::test::kLateCoreWords);
    EXPECT_TRUE(load(imageOf({delayOf()})));
    EXPECT_EQ(pollWaitsIn(log_), dsp::test::kLateCoreWaits);
}

/// A core silent for the whole window is Unhealthy; the PLL read is the one
/// read that is not of the status.
// uses-cert: stamp GOLD 52DA-CDE8-1DDD-5E97
TEST_F(ProgramLoaderTest, GivesUpOnASilentCoreAfterTheWindow)
{
    answer(dsp::test::kCoreStatusAddress, dsp::test::kSilentLow);
    const Outcome done = load(imageOf({delayOf()}));
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::Unhealthy);
    EXPECT_EQ(readsIn(log_) - 1, dsp::test::kCoreWindowReads);
}

/// A core idle for the whole window is not running, and its word is kept.
// uses-cert: stamp GOLD 3957-994B-C658-3E7D
TEST_F(ProgramLoaderTest, GivesUpOnAnIdleCoreAfterTheWindow)
{
    answer(dsp::test::kCoreStatusAddress, dsp::test::kStoppedCore);
    const Buffer bytes = imageOf({delayOf()});
    const auto image = dsp::ProgramImage::parse(bytes);
    ASSERT_TRUE(image);
    dsp::ProgramLoader loader{bus_, delay_};
    const Outcome done = loader.load(*image, {});
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::CoreNotRunning);
    EXPECT_EQ(loader.startWords().status,
              dsp::CoreStatusWord{dsp::test::kStoppedCore});
    EXPECT_EQ(readsIn(log_) - 1, dsp::test::kCoreWindowReads);
}

/// A core already running is not waited for.
// uses-cert: stamp GOLD A119-D7E3-88AC-14A2
TEST_F(ProgramLoaderTest, DoesNotWaitForARunningCore)
{
    answer(dsp::test::kCoreStatusAddress, dsp::test::kSleepingCore);
    EXPECT_TRUE(load(imageOf({delayOf()})));
    EXPECT_EQ(pollWaitsIn(log_), 0);
}

/// A bus error during the poll ends it at once, with its own cause.
// uses-cert: stamp GOLD A3F0-AF59-3D3E-6DE0
TEST_F(ProgramLoaderTest, PollEndsAtABusError)
{
    answer(dsp::test::kCoreStatusAddress, dsp::test::kSilentLow);
    bus_.failOnCall(dsp::test::kThirdCall);
    const Outcome done = load(imageOf({delayOf()}));
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::Spi);
    EXPECT_EQ(readsIn(log_), dsp::test::kThirdCall);
}
