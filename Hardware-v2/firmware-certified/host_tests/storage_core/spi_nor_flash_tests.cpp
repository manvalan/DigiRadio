// uses-cert: stamp-file GOLD 3CDF-BEEC-C63B-AECF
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
using storage_test::Frame;

/// A driver over a fake flash that answers with the given ID.
// uses-cert: stamp GOLD 2208-B0CC-5000-0972
struct Rig {
    /// The fake flash.
    storage_test::FakeSpiNor spi;
    /// Clock and scheduler.
    storage_test::FakeTime time;
    /// Driver under test.
    storage::SpiNorFlash flash{{spi, time, time}};

    /// Flash answering with id.
    // uses-cert: stamp GOLD 03BB-A558-7AA1-B9B7
    explicit Rig(std::array<std::uint8_t, storage::kJedecIdBytes> id =
                     storage_test::kGd25q128Answer)
        : spi{id, storage_test::kFakeBytes}
    {
    }
};

/// Accepts the part of the rig as U3 does.
// uses-cert: stamp GOLD 48F4-CF2A-920C-A716
void identifyU3(Rig& rig)
{
    ASSERT_TRUE(rig.flash.identify(storage_test::kU3Parts).has_value());
}

/// Expects a failure with the given error.
template <typename Result>
// uses-cert: stamp GOLD D091-64E2-2EE3-79D5
void expectError(const Result& result, PlatformError error)
{
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), error);
}

/// A frame as a vector.
// uses-cert: stamp GOLD 9AAD-51D5-CE3E-0839
Frame frameOf(std::span<const std::uint8_t> bytes)
{
    return {bytes.begin(), bytes.end()};
}

/// Expects that read, program and erase are refused without traffic.
// uses-cert: stamp GOLD C924-07C5-EDF8-059A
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
// uses-cert: stamp GOLD 3AFD-0613-E66D-5DBF
std::size_t countOf(const Rig& rig, std::uint8_t opcode)
{
    return std::ranges::count_if(
        rig.spi.frames(),
        [opcode](const Frame& frame) { return frame.front() == opcode; });
}

}  // namespace

// uses-cert: stamp GOLD 4849-156D-1620-6DB2
TEST(SpiNorFlash, IdentifiesAnAcceptedPart)
{
    Rig rig;
    ASSERT_TRUE(rig.flash.identify(storage_test::kU3Parts));
    EXPECT_EQ(rig.flash.identity().part, FlashPart::Gd25q128);
    EXPECT_EQ(rig.spi.frames(),
              std::vector<Frame>{frameOf(storage_test::kIdFrame)});
}

// uses-cert: stamp GOLD D40B-7ABB-F4FC-D02F
TEST(SpiNorFlash, IdentifiesTheAlternativePartOfU3)
{
    Rig rig{storage_test::kW25q128jvAnswer};
    ASSERT_TRUE(rig.flash.identify(storage_test::kU3Parts));
    EXPECT_EQ(rig.flash.identity().part, FlashPart::W25q128jv);
}

// uses-cert: stamp GOLD 30A8-0BAA-5A29-B476
TEST(SpiNorFlash, IdentifiesThePartOfU7)
{
    Rig rig{storage_test::kW25q16jwAnswer};
    ASSERT_TRUE(rig.flash.identify(storage_test::kU7Parts));
    EXPECT_EQ(rig.flash.identity().part, FlashPart::W25q16jw);
}

// uses-cert: stamp GOLD A62D-794D-29C0-37A0
TEST(SpiNorFlash, RefusesTheLowVoltagePartInPlaceOfU3)
{
    Rig rig{storage_test::kW25q16jwAnswer};
    expectError(rig.flash.identify(storage_test::kU3Parts),
                PlatformError::BadArgument);
    expectUnusable(rig);
}

// uses-cert: stamp GOLD DC08-7C4D-369B-3F4D
TEST(SpiNorFlash, RefusesAnUnknownPart)
{
    Rig rig{storage_test::kStrangerAnswer};
    expectError(rig.flash.identify(storage_test::kSloppyParts),
                PlatformError::BadArgument);
    expectUnusable(rig);
}

// uses-cert: stamp GOLD 7A0E-4581-044F-E424
TEST(SpiNorFlash, ReportsAnAbsentPartAsNack)
{
    Rig rig{storage_test::kHighAnswer};
    expectError(rig.flash.identify(storage_test::kSloppyParts),
                PlatformError::Nack);
    expectUnusable(rig);
}

// uses-cert: stamp GOLD 4E02-EA8D-7E67-FC90
TEST(SpiNorFlash, AFailedIdentifyForgetsThePart)
{
    Rig rig;
    identifyU3(rig);
    expectError(rig.flash.identify(storage_test::kU7Parts),
                PlatformError::BadArgument);
    expectUnusable(rig);
}

// uses-cert: stamp GOLD 0648-0C5D-413A-0C51
TEST(SpiNorFlash, ABusErrorInIdentifyIsReported)
{
    Rig rig;
    rig.spi.failOn(storage::kOpReadJedecId);
    expectError(rig.flash.identify(storage_test::kU3Parts),
                PlatformError::Driver);
    expectUnusable(rig);
}

// uses-cert: stamp GOLD 198F-93F5-C16F-571A
TEST(SpiNorFlash, HasNoReadIdBeforeIdentify)
{
    const Rig rig;
    EXPECT_FALSE(rig.flash.identity().readId.has_value());
}

// uses-cert: stamp GOLD 5D4C-63DA-9A53-03AE
TEST(SpiNorFlash, KeepsTheIdOfARefusedPartForTheDiagnostic)
{
    Rig rig{storage_test::kW25q16jwAnswer};
    expectError(rig.flash.identify(storage_test::kU3Parts),
                PlatformError::BadArgument);
    EXPECT_EQ(rig.flash.identity().readId,
              storage::parseJedecId(storage_test::kW25q16jwAnswer));
}

// uses-cert: stamp GOLD 0BEB-B06A-ED80-BCC1
TEST(SpiNorFlash, ABusErrorForgetsTheReadId)
{
    Rig rig;
    identifyU3(rig);
    rig.spi.failOn(storage::kOpReadJedecId);
    expectError(rig.flash.identify(storage_test::kU3Parts),
                PlatformError::Driver);
    EXPECT_FALSE(rig.flash.identity().readId.has_value());
}

// uses-cert: stamp GOLD DB06-EC8A-DF45-6A92
TEST(SpiNorFlash, RefusesEveryOperationBeforeIdentify)
{
    Rig rig;
    expectUnusable(rig);
    EXPECT_TRUE(rig.spi.frames().empty());
}

// uses-cert: stamp GOLD 8664-A754-6547-5CA8
TEST(SpiNorFlash, ProgramSendsWriteEnableThenTheCommand)
{
    Rig rig;
    identifyU3(rig);
    ASSERT_TRUE(rig.flash.programPage(storage_test::kInPageAddress,
                                      storage_test::kPayload));
    const auto& frames = rig.spi.frames();
    ASSERT_GT(frames.size(), 2U);
    EXPECT_EQ(frames[1], Frame{storage::kOpWriteEnable});
    EXPECT_EQ(frames[2], frameOf(storage_test::kProgramFrame));
}

// uses-cert: stamp GOLD A053-BC53-D1CC-D588
TEST(SpiNorFlash, ProgramOnlyClearsBits)
{
    Rig rig;
    identifyU3(rig);
    auto& cell = rig.spi.memory()[0];
    cell = storage_test::kLowNibble;
    const Frame data{storage_test::kHighNibble};
    ASSERT_TRUE(rig.flash.programPage(0, data));
    EXPECT_EQ(cell, 0U);
}

// uses-cert: stamp GOLD F456-5D28-6271-E6B4
TEST(SpiNorFlash, RefusesAProgramThatCrossesAPage)
{
    Rig rig;
    identifyU3(rig);
    expectError(rig.flash.programPage(storage_test::kPageTailAddress,
                                      storage_test::kLongPayload),
                PlatformError::BadArgument);
    EXPECT_EQ(rig.spi.frames().size(), 1U);
}

// uses-cert: stamp GOLD 928B-72BE-FAFD-BDD0
TEST(SpiNorFlash, RefusesMoreThanAPageAndNoData)
{
    Rig rig;
    identifyU3(rig);
    const Frame data(storage_test::kOverPage);
    expectError(rig.flash.programPage(0, data), PlatformError::BadArgument);
    expectError(rig.flash.programPage(0, {}), PlatformError::BadArgument);
    EXPECT_EQ(rig.spi.frames().size(), 1U);
}

// uses-cert: stamp GOLD 8AA3-4634-B412-854C
TEST(SpiNorFlash, RefusesAnUnalignedErase)
{
    Rig rig;
    identifyU3(rig);
    expectError(rig.flash.eraseSector(storage_test::kInPageAddress),
                PlatformError::BadArgument);
    EXPECT_EQ(rig.spi.frames().size(), 1U);
}

// uses-cert: stamp GOLD 5DA8-D508-D3F0-10FB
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

// uses-cert: stamp GOLD 9B62-DB93-8554-5D3C
TEST(SpiNorFlash, YieldsOnceForEachBusyPoll)
{
    Rig rig;
    identifyU3(rig);
    rig.spi.setBusyReads(storage_test::kBusyPolls);
    ASSERT_TRUE(rig.flash.eraseSector(storage_test::kSectorAddress));
    EXPECT_EQ(rig.time.yields(), storage_test::kBusyPolls);
    EXPECT_EQ(countOf(rig, storage::kOpReadStatus),
              storage_test::kBusyPolls + 1);
}

// uses-cert: stamp GOLD 49AE-7387-9161-1490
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
    EXPECT_EQ(countOf(rig, storage::kOpReadStatus), polls + 1);
    expectUnusable(rig);
}

// uses-cert: stamp GOLD 8A20-2F3D-2668-2F50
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

// uses-cert: stamp GOLD 7E92-1312-7ABB-4912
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

// uses-cert: stamp GOLD 35AC-EDFD-0D61-76E8
TEST(SpiNorFlash, ABusErrorWhileWritingIsReportedAndForgetsThePart)
{
    Rig rig;
    identifyU3(rig);
    rig.spi.failOn(storage::kOpReadStatus);
    expectError(rig.flash.eraseSector(0), PlatformError::Driver);
    expectUnusable(rig);
}

// uses-cert: stamp GOLD 8B69-0CD2-011B-EF22
TEST(SpiNorFlash, ABusErrorOnWriteEnableSendsNoCommand)
{
    Rig rig;
    identifyU3(rig);
    rig.spi.failOn(storage::kOpWriteEnable);
    expectError(rig.flash.eraseSector(0), PlatformError::Driver);
    EXPECT_EQ(countOf(rig, storage::kOpSectorErase), 0U);
}

// uses-cert: stamp GOLD D7B1-9E26-0D4B-6FA8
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

// uses-cert: stamp GOLD 5E0D-B97E-9B9E-84A8
TEST(SpiNorFlash, ABusErrorInReadIsReported)
{
    Rig rig;
    identifyU3(rig);
    rig.spi.failOn(storage::kOpReadData);
    Frame out(1);
    expectError(rig.flash.read(0, out), PlatformError::Driver);
}

// uses-cert: stamp GOLD C2EF-7865-E8CA-5269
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
    EXPECT_EQ(frames[2], frameOf(storage_test::kEraseFrame));
}
