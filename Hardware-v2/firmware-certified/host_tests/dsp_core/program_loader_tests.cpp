// uses-cert: stamp-file GOLD AB5E-3A6B-1CC4-895A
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
// uses-cert: stamp GOLD 30DB-6132-A18C-832A
struct Step {
    /// Write or delay.
    std::uint8_t kind;
    /// Target address.
    std::uint16_t address;
    /// Data of the record.
    Buffer data;
};

/// A write record.
// uses-cert: stamp GOLD D3AA-C5C2-C421-D095
Step writeOf(std::uint16_t address, std::span<const std::uint8_t> data)
{
    return {dsp::kImageKindWrite, address, {data.begin(), data.end()}};
}

/// A delay record.
// uses-cert: stamp GOLD 0EDA-AA5D-CFA8-E81C
Step delayOf()
{
    return {dsp::kImageKindDelay, dsp::kDelayAddress,
            {dsp::test::kDelayCount.begin(), dsp::test::kDelayCount.end()}};
}

/// Bytes that differ from one block to the next.
// uses-cert: stamp GOLD AF69-5B6F-5C73-A3E9
Buffer pattern(std::size_t size)
{
    Buffer bytes(size);
    for (std::size_t i = 0; i < size; ++i) {
        bytes[i] = static_cast<std::uint8_t>(i % dsp::test::kPatternPeriod);
    }
    return bytes;
}

/// Appends a 16-bit number, high byte first.
// uses-cert: stamp GOLD 1E28-64BD-4D61-D356
void put16(Buffer& out, std::size_t value)
{
    out.push_back(static_cast<std::uint8_t>(value >> dsp::kByteBits));
    out.push_back(static_cast<std::uint8_t>(value & dsp::kByteMask));
}

/// The image holding the steps, in the committed format.
// uses-cert: stamp GOLD A339-0B0C-AA7C-1006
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
// uses-cert: stamp GOLD F5F9-F242-9283-78C6
Buffer registerBytes(std::uint16_t value)
{
    Buffer bytes;
    put16(bytes, value);
    return bytes;
}

/// The committed image of program v5.
// uses-cert: stamp GOLD A5AC-03B5-7069-AAEC
Buffer committedImage()
{
    std::ifstream file{DSP_PROGRAM_V5_PATH, std::ios::binary};
    return {std::istreambuf_iterator<char>{file}, {}};
}

/// A loader on fakes whose chip reports a locked PLL and a running core.
// uses-cert: stamp GOLD 2944-A5AE-A896-8821
class ProgramLoaderTest : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 8146-1814-2410-5BAF
    ProgramLoaderTest()
    {
        answer(dsp::test::kPllLockAddress, dsp::test::kPllLocked);
        answer(dsp::test::kCoreStatusAddress, dsp::test::kCoreRunning);
    }

    /// Forces the value of a status register.
    // uses-cert: stamp GOLD 471C-F108-2DFA-9443
    void answer(std::uint16_t address, std::uint16_t value)
    {
        bus_.serve(address, registerBytes(value));
    }

    /// Parses the bytes and downloads them.
    // uses-cert: stamp GOLD 9333-7F76-5193-604F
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
    // uses-cert: stamp GOLD A36F-41F2-B9B9-0DEF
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
// uses-cert: stamp GOLD 5167-4F0F-3409-FC82
std::size_t readsIn(const dsp::fakes::CallLog& log)
{
    return static_cast<std::size_t>(std::ranges::count(log, "bus.read"));
}

/// Waits of the status poll noted in the log.
// uses-cert: stamp GOLD 8D87-D563-277E-FF7E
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
// uses-cert: stamp GOLD 79C7-04CC-D569-477F
Buffer sentBytes(const dsp::fakes::FakeAdauBus& bus)
{
    Buffer all;
    for (const auto& write : bus.writes()) {
        all.insert(all.end(), write.data.begin(), write.data.end());
    }
    return all;
}

/// The bytes of all write records, one after the other.
// uses-cert: stamp GOLD 088C-F91F-39EE-74C9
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
// uses-cert: stamp GOLD 7E10-690C-1302-F1AA
bool sentToRegister(const dsp::fakes::FakeAdauBus& bus,
                    std::uint16_t address, std::uint16_t value)
{
    return std::ranges::any_of(bus.writes(), [&](const auto& write) {
        return write.address == address && write.data == registerBytes(value);
    });
}

}  // namespace

/// Memory is cut into blocks of 4080 bytes, 1020 words apart.
// uses-cert: stamp GOLD 1231-2D8B-1AFD-CD99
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
// uses-cert: stamp GOLD E15C-7824-A98E-62FD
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
// uses-cert: stamp GOLD 33EF-DEBD-BE60-6208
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
// uses-cert: stamp GOLD 006F-CEF1-E7E9-EA13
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
// uses-cert: stamp GOLD 4E66-2E7E-B61C-A292
TEST_F(ProgramLoaderTest, DelayRecordWaitsElevenMs)
{
    ASSERT_TRUE(load(imageOf({delayOf()})));
    ASSERT_FALSE(log_.empty());
    EXPECT_EQ(log_.front(),
              "delay.wait " + std::to_string(dsp::test::kExportDelayMs));
    EXPECT_TRUE(bus_.writes().empty());
}

/// A silent chip or a wrong PLL value is never a success.
// uses-cert: stamp GOLD 2599-9353-3087-7623
TEST_F(ProgramLoaderTest, RefusesEveryBadPllValue)
{
    for (const std::uint16_t value : dsp::test::kBadPllValues) {
        answer(dsp::test::kPllLockAddress, value);
        EXPECT_FALSE(load(imageOf({delayOf()}))) << value;
    }
}

/// A core that reads silent or stopped is never a success.
// uses-cert: stamp GOLD E289-17EF-F7BC-A1B1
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
// uses-cert: stamp GOLD A642-E4C7-B2E4-4FDC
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
// uses-cert: stamp GOLD 5A85-D817-3427-A551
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
// uses-cert: stamp GOLD D7CE-786B-22AE-24E2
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
// uses-cert: stamp GOLD F743-F700-778D-EB98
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
// uses-cert: stamp GOLD F506-84C2-1D46-1B51
TEST_F(ProgramLoaderTest, ReadBackErrorIsReturned)
{
    bus_.failOnCall(dsp::test::kSecondCall);
    const Outcome done = load(
        imageOf({writeOf(dsp::test::kDm1Address, dsp::test::kMemoryWord)}));
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::Spi);
}

/// A failed status read keeps its own cause.
// uses-cert: stamp GOLD 4B34-41C5-34E6-6587
TEST_F(ProgramLoaderTest, StatusReadErrorIsReturned)
{
    bus_.failOnCall(dsp::test::kFirstCall);
    const Outcome done = load(imageOf({delayOf()}));
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::Spi);
}

/// The override is sent in place of the value of the image.
// uses-cert: stamp GOLD 494F-FE5A-45B5-A5E5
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
// uses-cert: stamp GOLD B79F-DD1E-E6A0-D5A4
TEST_F(ProgramLoaderTest, OverrideInsideALongerWrite)
{
    ASSERT_TRUE(load(imageOf({writeOf(dsp::test::kBeforeSerialByte,
                                      dsp::test::kThreeRegisters)}),
                     kBoardOverride));
    expectWrite(0, dsp::test::kBeforeSerialByte,
                dsp::test::kPatchedRegisters);
}

/// Without an override the value of the image is written.
// uses-cert: stamp GOLD 0FE7-0259-416D-3700
TEST_F(ProgramLoaderTest, WithoutOverrideTheOriginalIsWritten)
{
    ASSERT_TRUE(load(imageOf({writeOf(dsp::test::kSerialByte50Address,
                                      dsp::test::kExportSerialBytes)})));
    expectWrite(0, dsp::test::kSerialByte50Address,
                dsp::test::kExportSerialBytes);
}

/// The committed program loads, and only its bytes reach the bus.
// uses-cert: stamp GOLD A9BF-0C9F-3CC0-C616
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
// uses-cert: stamp GOLD 4BB3-8F38-757A-0326
TEST_F(ProgramLoaderTest, CommittedProgramTakesTheBoardValue)
{
    ASSERT_TRUE(load(committedImage(), kBoardOverride));
    EXPECT_FALSE(sentToRegister(bus_, dsp::test::kSerialByte50Address,
                                dsp::test::kExportSerialByte));
    EXPECT_TRUE(sentToRegister(bus_, dsp::test::kSerialByte50Address,
                               dsp::test::kBoardSerialByte));
}

/// Both cells of a pair take the new word; the cells around them keep theirs.
// uses-cert: stamp GOLD 5EAF-DFD2-367E-138F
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
// uses-cert: stamp GOLD 668E-F340-379B-F8DB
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
// uses-cert: stamp GOLD 81B1-7F40-9E1E-01BB
TEST_F(ProgramLoaderTest, WaitsForACoreThatStartsLate)
{
    bus_.serveCoreInTurn(dsp::test::kLateCoreWords);
    EXPECT_TRUE(load(imageOf({delayOf()})));
    EXPECT_EQ(pollWaitsIn(log_), dsp::test::kLateCoreWaits);
}

/// A core silent for the whole window is Unhealthy; the PLL read is the one
/// read that is not of the status.
// uses-cert: stamp GOLD A714-3592-F2F3-8CC9
TEST_F(ProgramLoaderTest, GivesUpOnASilentCoreAfterTheWindow)
{
    answer(dsp::test::kCoreStatusAddress, dsp::test::kSilentLow);
    const Outcome done = load(imageOf({delayOf()}));
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::Unhealthy);
    EXPECT_EQ(readsIn(log_) - 1, dsp::test::kCoreWindowReads);
}

/// A core idle for the whole window is not running, and its word is kept.
// uses-cert: stamp GOLD 8B80-4B3F-0513-E83A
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
// uses-cert: stamp GOLD D5EB-4C6F-B653-6B51
TEST_F(ProgramLoaderTest, DoesNotWaitForARunningCore)
{
    answer(dsp::test::kCoreStatusAddress, dsp::test::kSleepingCore);
    EXPECT_TRUE(load(imageOf({delayOf()})));
    EXPECT_EQ(pollWaitsIn(log_), 0);
}

/// A bus error during the poll ends it at once, with its own cause.
// uses-cert: stamp GOLD 6045-2406-51E8-373C
TEST_F(ProgramLoaderTest, PollEndsAtABusError)
{
    answer(dsp::test::kCoreStatusAddress, dsp::test::kSilentLow);
    bus_.failOnCall(dsp::test::kThirdCall);
    const Outcome done = load(imageOf({delayOf()}));
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::Spi);
    EXPECT_EQ(readsIn(log_), dsp::test::kThirdCall);
}
