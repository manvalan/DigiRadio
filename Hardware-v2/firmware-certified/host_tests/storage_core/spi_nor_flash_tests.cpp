// uses-cert: stamp-file GOLD F207-1223-718F-FDEE
/// @file
/// Host tests of the SPI NOR flash driver.

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "fake_spi_nor.hpp"
#include "spi_nor_test_constants.hpp"
#include "storage/spi_nor_flash.hpp"
#include "storage_test_constants.hpp"

namespace {

using platform::PlatformError;
using storage::FlashPart;
using storage_test::Fault;
using storage_test::Frame;

/// A driver over a fake flash that answers with the given ID.
// uses-cert: stamp GOLD DEBF-8A2A-003A-23E1
struct Rig {
    /// The fake flash.
    storage_test::FakeSpiNor spi;
    /// Clock and scheduler.
    storage_test::FakeTime time;
    /// Driver under test.
    storage::SpiNorFlash flash{{spi, time, time}};

    /// Flash answering with id.
    // uses-cert: stamp GOLD B54A-CEE4-57D6-ADDC
    explicit Rig(std::array<std::uint8_t, storage::kJedecIdBytes> id =
                     storage_test::kGd25q128Answer)
        : spi{id, storage_test::kFakeBytes}
    {
    }
};

/// Accepts the part of the rig as U3 does.
// uses-cert: stamp GOLD FCB6-4107-F463-97F3
void identifyU3(Rig& rig)
{
    ASSERT_TRUE(rig.flash.identify(storage_test::kU3Parts).has_value());
}

/// Answers another byte while the command goes out, then the ID.
// uses-cert: stamp GOLD 9D89-156D-0644-4E9D
class PositionedReply final : public platform::ISpiDevice {
public:
    /// Fills in with kPositionedReply.
    // uses-cert: stamp GOLD 46F7-2752-E5C7-DC93
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> transfer(
        std::span<const std::uint8_t> /*out*/,
        std::span<std::uint8_t> in) override
    {
        std::ranges::copy(storage_test::kPositionedReply, in.begin());
        return platform::byteCount(in.size());
    }
};

/// Expects a failure with the given error.
template <typename Result>
// uses-cert: stamp GOLD C132-3F41-DC9E-DBAD
void expectError(const Result& result, PlatformError error)
{
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), error);
}

/// A frame as a vector.
// uses-cert: stamp GOLD E422-3808-08C7-8311
Frame frameOf(std::span<const std::uint8_t> bytes)
{
    return {bytes.begin(), bytes.end()};
}

/// Expects that read, program and erase are refused without traffic.
// uses-cert: stamp GOLD DDBE-C1B2-DEC2-30A5
void expectUnusable(Rig& rig)
{
    EXPECT_FALSE(rig.flash.identity().part.has_value());
    const auto before = rig.spi.frames().size();
    Frame out(1);
    expectError(rig.flash.read(0, out), PlatformError::BadArgument);
    expectError(rig.flash.programPage(0, storage_test::kPayload),
                PlatformError::BadArgument);
    expectError(rig.flash.eraseSector(0), PlatformError::BadArgument);
    EXPECT_EQ(rig.spi.frames().size(), before);
}

/// Number of frames that start with the opcode.
// uses-cert: stamp GOLD 407D-12F1-D9E5-036D
std::size_t countOf(const Rig& rig, std::uint8_t opcode)
{
    return std::ranges::count_if(
        rig.spi.frames(),
        [opcode](const Frame& frame) { return frame.front() == opcode; });
}

}  // namespace

// uses-cert: stamp GOLD BB34-0A28-D530-35DA
TEST(SpiNorFlash, IdentifiesAnAcceptedPart)
{
    Rig rig;
    ASSERT_TRUE(rig.flash.identify(storage_test::kU3Parts));
    EXPECT_EQ(rig.flash.identity().part, FlashPart::Gd25q128);
    EXPECT_EQ(rig.spi.frames(),
              std::vector<Frame>{frameOf(storage_test::kIdFrame)});
}

// uses-cert: stamp GOLD B119-7F9D-BEA8-775B
TEST(SpiNorFlash, IdentifiesTheAlternativePartOfU3)
{
    Rig rig{storage_test::kW25q128jvAnswer};
    ASSERT_TRUE(rig.flash.identify(storage_test::kU3Parts));
    EXPECT_EQ(rig.flash.identity().part, FlashPart::W25q128jv);
}

// uses-cert: stamp GOLD AEE6-9312-BADC-097F
TEST(SpiNorFlash, IdentifiesThePartOfU7)
{
    Rig rig{storage_test::kW25q16jwAnswer};
    ASSERT_TRUE(rig.flash.identify(storage_test::kU7Parts));
    EXPECT_EQ(rig.flash.identity().part, FlashPart::W25q16jw);
}

// uses-cert: stamp GOLD 6A48-9BBB-38E7-6BF7
TEST(SpiNorFlash, RefusesTheLowVoltagePartInPlaceOfU3)
{
    Rig rig{storage_test::kW25q16jwAnswer};
    expectError(rig.flash.identify(storage_test::kU3Parts),
                PlatformError::BadArgument);
    expectUnusable(rig);
}

// uses-cert: stamp GOLD 74B4-34A7-F986-8F3F
TEST(SpiNorFlash, RefusesAnUnknownPart)
{
    Rig rig{storage_test::kStrangerAnswer};
    expectError(rig.flash.identify(storage_test::kSloppyParts),
                PlatformError::BadArgument);
    expectUnusable(rig);
}

// uses-cert: stamp GOLD 47DC-E276-7194-6274
TEST(SpiNorFlash, TakesTheIdFromTheThreeBytesAfterTheCommand)
{
    PositionedReply spi;
    storage_test::FakeTime time;
    storage::SpiNorFlash flash{{spi, time, time}};
    ASSERT_TRUE(flash.identify(storage_test::kU3Parts));
    EXPECT_EQ(flash.identity().readId, storage_test::kPositionedId);
}

// uses-cert: stamp GOLD C04E-02B9-0108-5A4D
TEST(SpiNorFlash, ReportsAnAbsentPartAsNack)
{
    Rig rig{storage_test::kHighAnswer};
    expectError(rig.flash.identify(storage_test::kSloppyParts),
                PlatformError::Nack);
    expectUnusable(rig);
}

// uses-cert: stamp GOLD 26A0-32E7-FF5C-4680
TEST(SpiNorFlash, AFailedIdentifyForgetsThePart)
{
    Rig rig;
    identifyU3(rig);
    expectError(rig.flash.identify(storage_test::kU7Parts),
                PlatformError::BadArgument);
    expectUnusable(rig);
}

// uses-cert: stamp GOLD 2597-DDAC-9879-A9D0
TEST(SpiNorFlash, ABusErrorInIdentifyIsReported)
{
    Rig rig;
    rig.spi.failOn(storage::kOpReadJedecId);
    expectError(rig.flash.identify(storage_test::kU3Parts),
                PlatformError::Driver);
    expectUnusable(rig);
}

// uses-cert: stamp GOLD C189-547E-EC47-5581
TEST(SpiNorFlash, HasNoReadIdBeforeIdentify)
{
    const Rig rig;
    EXPECT_FALSE(rig.flash.identity().readId.has_value());
}

// uses-cert: stamp GOLD 9261-D2A9-8F07-E9D2
TEST(SpiNorFlash, KeepsTheIdOfARefusedPartForTheDiagnostic)
{
    Rig rig{storage_test::kW25q16jwAnswer};
    expectError(rig.flash.identify(storage_test::kU3Parts),
                PlatformError::BadArgument);
    EXPECT_EQ(rig.flash.identity().readId,
              storage::parseJedecId(storage_test::kW25q16jwAnswer));
}

// uses-cert: stamp GOLD 2114-E88D-CBA5-AA23
TEST(SpiNorFlash, ABusErrorForgetsTheReadId)
{
    Rig rig;
    identifyU3(rig);
    rig.spi.failOn(storage::kOpReadJedecId);
    expectError(rig.flash.identify(storage_test::kU3Parts),
                PlatformError::Driver);
    EXPECT_FALSE(rig.flash.identity().readId.has_value());
}

// uses-cert: stamp GOLD 5C3B-8F2A-1E52-073E
TEST(SpiNorFlash, RefusesEveryOperationBeforeIdentify)
{
    Rig rig;
    expectUnusable(rig);
    EXPECT_TRUE(rig.spi.frames().empty());
}

// uses-cert: stamp GOLD B292-AE1C-CB6E-58ED
TEST(SpiNorFlash, ProgramSendsWriteEnableThenTheCommand)
{
    Rig rig;
    identifyU3(rig);
    ASSERT_TRUE(rig.flash.programPage(storage_test::kInPageAddress,
                                      storage_test::kPayload));
    const auto& frames = rig.spi.frames();
    ASSERT_GT(frames.size(), storage_test::kCommandFrame);
    EXPECT_EQ(frames[1], Frame{storage::kOpWriteEnable});
    EXPECT_EQ(frames[2], frameOf(storage_test::kStatusFrame));
    EXPECT_EQ(frames[storage_test::kCommandFrame],
              frameOf(storage_test::kProgramFrame));
}

// uses-cert: stamp GOLD 39FA-CADD-4AC5-018C
TEST(SpiNorFlash, ProgramOnlyClearsBits)
{
    Rig rig;
    identifyU3(rig);
    auto& cell = rig.spi.memory()[0];
    cell = storage_test::kLowNibble;
    const Frame data{storage_test::kHighNibble};
    expectError(rig.flash.programPage(0, data), PlatformError::Driver);
    EXPECT_EQ(cell, 0U);
    expectUnusable(rig);
}

// uses-cert: stamp GOLD 4EA8-BAEB-F64C-02B2
TEST(SpiNorFlash, RefusesAProgramThatCrossesAPage)
{
    Rig rig;
    identifyU3(rig);
    expectError(rig.flash.programPage(storage_test::kPageTailAddress,
                                      storage_test::kLongPayload),
                PlatformError::BadArgument);
    EXPECT_EQ(rig.spi.frames().size(), 1U);
}

// uses-cert: stamp GOLD 10A5-14A8-E187-297C
TEST(SpiNorFlash, RefusesMoreThanAPageAndNoData)
{
    Rig rig;
    identifyU3(rig);
    const Frame data(storage_test::kOverPage);
    expectError(rig.flash.programPage(0, data), PlatformError::BadArgument);
    expectError(rig.flash.programPage(0, {}), PlatformError::BadArgument);
    EXPECT_EQ(rig.spi.frames().size(), 1U);
}

// uses-cert: stamp GOLD 1C6B-C272-BEAD-7830
TEST(SpiNorFlash, RefusesAnUnalignedErase)
{
    Rig rig;
    identifyU3(rig);
    expectError(rig.flash.eraseSector(storage_test::kInPageAddress),
                PlatformError::BadArgument);
    EXPECT_EQ(rig.spi.frames().size(), 1U);
}

// uses-cert: stamp GOLD 14B1-D7D6-4087-32AA
TEST(SpiNorFlash, RefusesAddressesBeyondThePart)
{
    Rig rig;
    identifyU3(rig);
    Frame out(2);
    expectError(rig.flash.read(storage_test::kLastU3Address, out),
                PlatformError::BadArgument);
    expectError(rig.flash.eraseSector(storage_test::kU3Bytes),
                PlatformError::BadArgument);
    expectError(rig.flash.programPage(storage_test::kU3Bytes,
                                      storage_test::kPayload),
                PlatformError::BadArgument);
    EXPECT_EQ(rig.spi.frames().size(), 1U);
}

// uses-cert: stamp GOLD B18D-F8F5-09C0-977D
TEST(SpiNorFlash, YieldsOnceForEachBusyPoll)
{
    Rig rig;
    identifyU3(rig);
    rig.spi.setBusyReads(storage_test::kBusyPolls);
    ASSERT_TRUE(rig.flash.eraseSector(storage_test::kSectorAddress));
    EXPECT_EQ(rig.time.yields(), storage_test::kBusyPolls);
    EXPECT_EQ(countOf(rig, storage::kOpReadStatus),
              storage_test::kBusyPolls + 2);
}

// uses-cert: stamp GOLD DD54-AB5B-ED24-07F2
TEST(SpiNorFlash, AnEraseThatNeverEndsTimesOutWithoutBusyLoop)
{
    static_assert(storage::kStatusPollMs <= storage::kMaxBusyLoopMs);
    Rig rig;
    identifyU3(rig);
    rig.spi.setBusyReads(storage_test::kStuck);
    expectError(rig.flash.eraseSector(0), PlatformError::Timeout);
    const auto polls =
        storage::kSectorEraseTimeoutMs / storage::kStatusPollMs;
    EXPECT_EQ(rig.time.yields(), polls);
    EXPECT_EQ(countOf(rig, storage::kOpReadStatus), polls + 2);
    expectUnusable(rig);
}

// uses-cert: stamp GOLD 48EB-33B4-E18F-54A8
TEST(SpiNorFlash, AProgramThatNeverEndsUsesItsOwnTimeout)
{
    Rig rig;
    identifyU3(rig);
    rig.spi.setBusyReads(storage_test::kStuck);
    expectError(rig.flash.programPage(0, storage_test::kPayload),
                PlatformError::Timeout);
    EXPECT_EQ(rig.time.yields(),
              storage::kPageProgramTimeoutMs / storage::kStatusPollMs);
}

// uses-cert: stamp GOLD 07AA-0D85-6FA0-0C93
TEST(SpiNorFlash, TheWaitSurvivesAWrapOfTheClock)
{
    Rig rig;
    identifyU3(rig);
    rig.time.setNow(storage_test::kNearWrap);
    rig.spi.setBusyReads(storage_test::kStuck);
    expectError(rig.flash.programPage(0, storage_test::kPayload),
                PlatformError::Timeout);
    EXPECT_EQ(rig.time.yields(),
              storage::kPageProgramTimeoutMs / storage::kStatusPollMs);
}

// uses-cert: stamp GOLD 6EC5-E371-1759-53B8
TEST(SpiNorFlash, ABusErrorWhileWritingIsReportedAndForgetsThePart)
{
    Rig rig;
    identifyU3(rig);
    rig.spi.inject(Fault::DeadAfterWrite);
    expectError(rig.flash.eraseSector(0), PlatformError::Driver);
    EXPECT_EQ(countOf(rig, storage::kOpSectorErase), 1U);
    expectUnusable(rig);
}

// uses-cert: stamp GOLD CCAC-1B5E-05DF-9FBE
TEST(SpiNorFlash, ABusErrorOnWriteEnableSendsNoCommand)
{
    Rig rig;
    identifyU3(rig);
    rig.spi.failOn(storage::kOpWriteEnable);
    expectError(rig.flash.eraseSector(0), PlatformError::Driver);
    EXPECT_EQ(countOf(rig, storage::kOpSectorErase), 0U);
}

// uses-cert: stamp GOLD 9879-2C3A-9B34-3BCA
TEST(SpiNorFlash, ReadReturnsTheMemoryAcrossPages)
{
    Rig rig;
    identifyU3(rig);
    auto& memory = rig.spi.memory();
    for (std::size_t i = 0; i < memory.size(); ++i) {
        memory[i] = static_cast<std::uint8_t>(i);
    }
    Frame out(storage_test::kLongRead);
    const auto count = rig.flash.read(storage_test::kInPageAddress, out);
    ASSERT_TRUE(count.has_value());
    EXPECT_EQ(*count, out.size());
    EXPECT_TRUE(std::equal(out.begin(), out.end(),
                           memory.begin() + storage_test::kInPageAddress));
}

// uses-cert: stamp GOLD BFEE-3FBC-8341-4BF4
TEST(SpiNorFlash, ABusErrorInReadIsReported)
{
    Rig rig;
    identifyU3(rig);
    rig.spi.failOn(storage::kOpReadData);
    Frame out(1);
    expectError(rig.flash.read(0, out), PlatformError::Driver);
}

// uses-cert: stamp GOLD 057C-AE5A-5659-3162
TEST(SpiNorFlash, EraseThenReadGivesErasedBytes)
{
    Rig rig;
    identifyU3(rig);
    std::ranges::fill(rig.spi.memory(), 0);
    ASSERT_TRUE(rig.flash.eraseSector(storage_test::kSectorAddress));
    Frame out(storage::kSectorBytes);
    ASSERT_TRUE(rig.flash.read(storage_test::kSectorAddress, out));
    EXPECT_EQ(out, Frame(out.size(), storage::kErasedByte));
    const auto& frames = rig.spi.frames();
    EXPECT_EQ(frames[storage_test::kCommandFrame],
              frameOf(storage_test::kEraseFrame));
}

// uses-cert: stamp GOLD 49E2-D428-B23D-7528
TEST(SpiNorFlash, AProtectedFlashGetsNoProgramOrErase)
{
    Rig rig;
    identifyU3(rig);
    rig.spi.inject(Fault::WriteProtected);
    expectError(rig.flash.programPage(0, storage_test::kPayload),
                PlatformError::WriteProtected);
    expectError(rig.flash.eraseSector(0), PlatformError::WriteProtected);
    EXPECT_EQ(countOf(rig, storage::kOpPageProgram), 0U);
    EXPECT_EQ(countOf(rig, storage::kOpSectorErase), 0U);
    EXPECT_TRUE(rig.flash.identity().part.has_value());
}

// uses-cert: stamp GOLD CB86-6162-1A30-2AAA
TEST(SpiNorFlash, AnIgnoredProgramIsNotAnsweredOk)
{
    Rig rig;
    identifyU3(rig);
    rig.spi.inject(Fault::IgnoreWrites);
    expectError(rig.flash.programPage(0, storage_test::kPayload),
                PlatformError::Driver);
    expectUnusable(rig);
}

// uses-cert: stamp GOLD 4BDD-2F90-C613-E045
TEST(SpiNorFlash, AnIgnoredEraseIsNotAnsweredOk)
{
    Rig rig;
    identifyU3(rig);
    rig.spi.memory()[storage_test::kLastSectorByte] = 0;
    rig.spi.inject(Fault::IgnoreWrites);
    expectError(rig.flash.eraseSector(storage_test::kSectorAddress),
                PlatformError::Driver);
    expectUnusable(rig);
}

// uses-cert: stamp GOLD 272B-6EEA-A113-AE61
TEST(SpiNorFlash, ReadsTheProgrammedBytesBack)
{
    Rig rig;
    identifyU3(rig);
    ASSERT_TRUE(rig.flash.programPage(storage_test::kInPageAddress,
                                      storage_test::kPayload));
    EXPECT_EQ(rig.spi.frames().back().front(), storage::kOpReadData);
    EXPECT_EQ(countOf(rig, storage::kOpReadData), 1U);
}

// uses-cert: stamp GOLD 02CB-089F-45B8-1492
TEST(SpiNorFlash, ReadsTheWholeErasedSectorBack)
{
    Rig rig;
    identifyU3(rig);
    ASSERT_TRUE(rig.flash.eraseSector(storage_test::kSectorAddress));
    EXPECT_EQ(rig.spi.frames().back().front(), storage::kOpReadData);
    EXPECT_EQ(countOf(rig, storage::kOpReadData),
              storage::kSectorBytes / storage::kPageBytes);
}

// uses-cert: stamp GOLD 7323-4AED-C477-92CC
TEST(SpiNorFlash, ABusErrorInTheReadBackForgetsThePart)
{
    Rig rig;
    identifyU3(rig);
    rig.spi.failOn(storage::kOpReadData);
    expectError(rig.flash.programPage(0, storage_test::kPayload),
                PlatformError::Driver);
    expectUnusable(rig);
}
