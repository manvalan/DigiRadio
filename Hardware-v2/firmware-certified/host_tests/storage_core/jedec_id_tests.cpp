// uses-cert: stamp-file GOLD 7D78-8AF6-E282-E4F3
/// @file
/// Host tests of the flash identity and of its diagnostic verdict.

#include <gtest/gtest.h>

#include "storage/flash_ids.hpp"
#include "storage/jedec_id.hpp"
#include "spi_nor_test_constants.hpp"
#include "storage_test_constants.hpp"

namespace {

using platform::PlatformError;
using storage::FlashPart;
using storage::FlashReason;
using storage::Verdict;

/// Part named by an answer of the flash.
// uses-cert: stamp GOLD 0AC1-35E6-13E2-0784
FlashPart partOf(const std::array<std::uint8_t, storage::kJedecIdBytes>& raw)
{
    return storage::identify(storage::parseJedecId(raw));
}

/// Expects the verdict of an answer where a GD25Q128 is wanted.
// uses-cert: stamp GOLD 9CCD-2C9D-47FA-046B
storage::FlashVerdict verdictOf(
    const std::array<std::uint8_t, storage::kJedecIdBytes>& raw)
{
    const std::array wanted{FlashPart::Gd25q128};
    return storage::diagVerdict(storage::parseJedecId(raw), wanted);
}

/// Expects a failed verdict for the reason that carries the bytes read.
// uses-cert: stamp GOLD 07F1-E603-D0E8-85D8
void expectFailWithBytes(
    const std::array<std::uint8_t, storage::kJedecIdBytes>& raw,
    FlashReason reason)
{
    const storage::FlashVerdict got = verdictOf(raw);
    EXPECT_EQ(got.verdict, Verdict::Fail);
    EXPECT_EQ(got.reason, reason);
    EXPECT_EQ(got.readId, storage::parseJedecId(raw));
}

// uses-cert: stamp GOLD CEC6-C078-E14A-8AB3
TEST(JedecId, KeepsTheBytesInOrder)
{
    const storage::JedecId id =
        storage::parseJedecId(storage_test::kW25q16jwAnswer);
    EXPECT_EQ(id.manufacturer, storage_test::kW25q16jwAnswer[0]);
    EXPECT_EQ(id.type, storage_test::kW25q16jwAnswer[1]);
    EXPECT_EQ(id.capacity, storage_test::kW25q16jwAnswer[2]);
}

// uses-cert: stamp GOLD 7788-5520-DFF7-442B
TEST(JedecId, IdentifiesTheKnownParts)
{
    EXPECT_EQ(partOf(storage_test::kGd25q128Answer), FlashPart::Gd25q128);
    EXPECT_EQ(partOf(storage_test::kW25q16jwAnswer), FlashPart::W25q16jw);
    EXPECT_EQ(partOf(storage_test::kW25q128jvAnswer), FlashPart::W25q128jv);
}

// uses-cert: stamp GOLD 2110-0A60-FDD6-C94F
TEST(JedecId, CallsABlankAnswerAbsent)
{
    EXPECT_EQ(partOf(storage_test::kHighAnswer), FlashPart::Absent);
    EXPECT_EQ(partOf(storage_test::kLowAnswer), FlashPart::Absent);
}

// uses-cert: stamp GOLD 84FB-4AAC-AEAF-8695
TEST(JedecId, CallsAnyOtherAnswerUnknown)
{
    EXPECT_EQ(partOf(storage_test::kStrangerAnswer), FlashPart::Unknown);
}

// uses-cert: stamp GOLD 03BD-3220-C396-9C35
TEST(JedecId, TellsTheSizeOfTheKnownParts)
{
    EXPECT_EQ(storage::capacityBytes(FlashPart::Gd25q128),
              storage_test::kSize16Mib);
    EXPECT_EQ(storage::capacityBytes(FlashPart::W25q16jw),
              storage_test::kSize2Mib);
    EXPECT_EQ(storage::capacityBytes(FlashPart::W25q128jv),
              storage_test::kSize16Mib);
}

// uses-cert: stamp GOLD 3A4E-3161-F492-E7BF
TEST(JedecId, HasNoSizeForAnAbsentOrUnknownPart)
{
    EXPECT_EQ(storage::capacityBytes(FlashPart::Absent).error(),
              PlatformError::BadArgument);
    EXPECT_EQ(storage::capacityBytes(FlashPart::Unknown).error(),
              PlatformError::BadArgument);
}

// uses-cert: stamp GOLD 05F6-76B5-A286-C659
TEST(ExpectPart, AcceptsTheWantedPart)
{
    EXPECT_TRUE(storage::expectPart(FlashPart::Gd25q128,
                                    FlashPart::Gd25q128));
}

// uses-cert: stamp GOLD 867F-A7E2-F85B-73B4
TEST(ExpectPart, RefusesTheSwappedPart)
{
    EXPECT_EQ(storage::expectPart(FlashPart::W25q16jw, FlashPart::Gd25q128)
                  .error(),
              PlatformError::BadArgument);
}

// uses-cert: stamp GOLD F698-B419-DED4-ACB0
TEST(ExpectPart, ReportsAnAbsentPartAsNack)
{
    EXPECT_EQ(storage::expectPart(FlashPart::Absent, FlashPart::Gd25q128)
                  .error(),
              PlatformError::Nack);
}

// uses-cert: stamp GOLD F4BC-BA33-8878-7446
TEST(ExpectPart, NeverAcceptsAPartThatWasNotRead)
{
    EXPECT_FALSE(storage::expectPart(FlashPart::Absent, FlashPart::Absent));
    EXPECT_FALSE(storage::expectPart(FlashPart::Unknown,
                                     FlashPart::Unknown));
}

// uses-cert: stamp GOLD F67B-3584-D75D-897C
TEST(FlashVerdict, PassesOnlyTheWantedPart)
{
    const auto got = verdictOf(storage_test::kGd25q128Answer);
    EXPECT_EQ(got.verdict, Verdict::Pass);
    EXPECT_EQ(got.reason, FlashReason::None);
}

// uses-cert: stamp GOLD 8D85-DC64-4DC8-AFA6
TEST(FlashVerdict, NamesWhyItFails)
{
    const auto silent = verdictOf(storage_test::kHighAnswer);
    EXPECT_EQ(silent.verdict, Verdict::Fail);
    EXPECT_EQ(silent.reason, FlashReason::Absent);
}

// uses-cert: stamp GOLD B533-2326-629B-B125
TEST(FlashVerdict, CarriesTheBytesOfAnUnknownId)
{
    expectFailWithBytes(
        storage_test::kStrangerAnswer, FlashReason::UnknownPart);
    expectFailWithBytes(
        storage_test::kW25q16jwImAnswer, FlashReason::UnknownPart);
}

// uses-cert: stamp GOLD 3BD0-578D-5F0E-29FE
TEST(FlashVerdict, TellsASwappedPartApartAndCarriesItsBytes)
{
    expectFailWithBytes(
        storage_test::kW25q16jwAnswer, FlashReason::WrongPart);
    expectFailWithBytes(
        storage_test::kW25q128jvAnswer, FlashReason::WrongPart);
}

// uses-cert: stamp GOLD D560-CFA1-473D-01CD
TEST(FlashIds, TableHoldsExactlyTheThreeParts)
{
    ASSERT_EQ(storage::kFlashIds.size(), storage_test::kKnownPartCount);
    for (const storage::FlashIdEntry& entry : storage::kFlashIds) {
        EXPECT_EQ(storage::identify(entry.id), entry.part);
    }
}

// uses-cert: stamp GOLD 2187-2E3D-CA31-6929
TEST(FlashDiagVerdict, PassesTheAlternativePartOfU3)
{
    const storage::FlashVerdict got = storage::diagVerdict(
        storage::parseJedecId(storage_test::kW25q128jvAnswer),
        storage_test::kU3Parts);
    EXPECT_EQ(got.verdict, Verdict::Pass);
    EXPECT_EQ(got.reason, FlashReason::None);
}

// uses-cert: stamp GOLD DAF8-631F-AF86-1A16
TEST(FlashDiagVerdict, FailsTheLowVoltagePartAmongTheU3Parts)
{
    const storage::FlashVerdict got = storage::diagVerdict(
        storage::parseJedecId(storage_test::kW25q16jwAnswer),
        storage_test::kU3Parts);
    EXPECT_EQ(got.verdict, Verdict::Fail);
    EXPECT_EQ(got.reason, FlashReason::WrongPart);
}

// uses-cert: stamp GOLD 6644-9DA5-CE5C-FAC3
TEST(FlashDiagVerdict, NoAcceptedPartNeverPasses)
{
    const storage::FlashVerdict got = storage::diagVerdict(
        storage::parseJedecId(storage_test::kGd25q128Answer), {});
    EXPECT_EQ(got.verdict, Verdict::Fail);
}

}  // namespace
