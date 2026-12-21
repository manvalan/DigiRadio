// uses-cert: stamp-file GOLD 8D02-47BD-3F06-F418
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
// uses-cert: stamp GOLD 23CE-C292-ED70-1374
FlashPart partOf(const std::array<std::uint8_t, storage::kJedecIdBytes>& raw)
{
    return storage::identify(storage::parseJedecId(raw));
}

/// Expects the verdict of an answer where a GD25Q128 is wanted.
// uses-cert: stamp GOLD 1213-66DC-C445-851D
storage::FlashVerdict verdictOf(
    const std::array<std::uint8_t, storage::kJedecIdBytes>& raw)
{
    const std::array wanted{FlashPart::Gd25q128};
    return storage::diagVerdict(storage::parseJedecId(raw), wanted);
}

/// Expects a failed verdict for the reason that carries the bytes read.
// uses-cert: stamp GOLD A1D1-E271-01A9-BF2B
void expectFailWithBytes(
    const std::array<std::uint8_t, storage::kJedecIdBytes>& raw,
    FlashReason reason)
{
    const storage::FlashVerdict got = verdictOf(raw);
    EXPECT_EQ(got.verdict, Verdict::Fail);
    EXPECT_EQ(got.reason, reason);
    EXPECT_EQ(got.readId, storage::parseJedecId(raw));
}

// uses-cert: stamp GOLD 39D1-A97F-F0C1-6794
TEST(JedecId, KeepsTheBytesInOrder)
{
    const storage::JedecId id =
        storage::parseJedecId(storage_test::kW25q16jwAnswer);
    EXPECT_EQ(id.manufacturer, storage_test::kW25q16jwAnswer[0]);
    EXPECT_EQ(id.type, storage_test::kW25q16jwAnswer[1]);
    EXPECT_EQ(id.capacity, storage_test::kW25q16jwAnswer[2]);
}

// uses-cert: stamp GOLD 3B84-58EB-46DE-C247
TEST(JedecId, IdentifiesTheKnownParts)
{
    EXPECT_EQ(partOf(storage_test::kGd25q128Answer), FlashPart::Gd25q128);
    EXPECT_EQ(partOf(storage_test::kW25q16jwAnswer), FlashPart::W25q16jw);
    EXPECT_EQ(partOf(storage_test::kW25q128jvAnswer), FlashPart::W25q128jv);
}

// uses-cert: stamp GOLD A04A-52E4-2B60-D19B
TEST(JedecId, CallsABlankAnswerAbsent)
{
    EXPECT_EQ(partOf(storage_test::kHighAnswer), FlashPart::Absent);
    EXPECT_EQ(partOf(storage_test::kLowAnswer), FlashPart::Absent);
}

// uses-cert: stamp GOLD 821A-2273-5D6F-C903
TEST(JedecId, CallsAnyOtherAnswerUnknown)
{
    EXPECT_EQ(partOf(storage_test::kStrangerAnswer), FlashPart::Unknown);
}

// uses-cert: stamp GOLD B50F-4A6A-45C5-F2D8
TEST(JedecId, TellsTheSizeOfTheKnownParts)
{
    EXPECT_EQ(storage::capacityBytes(FlashPart::Gd25q128),
              storage_test::kSize16Mib);
    EXPECT_EQ(storage::capacityBytes(FlashPart::W25q16jw),
              storage_test::kSize2Mib);
    EXPECT_EQ(storage::capacityBytes(FlashPart::W25q128jv),
              storage_test::kSize16Mib);
}

// uses-cert: stamp GOLD 1095-B644-E984-604D
TEST(JedecId, HasNoSizeForAnAbsentOrUnknownPart)
{
    EXPECT_EQ(storage::capacityBytes(FlashPart::Absent).error(),
              PlatformError::BadArgument);
    EXPECT_EQ(storage::capacityBytes(FlashPart::Unknown).error(),
              PlatformError::BadArgument);
}

// uses-cert: stamp GOLD 7E14-33E2-F672-6EA5
TEST(ExpectPart, AcceptsTheWantedPart)
{
    EXPECT_TRUE(storage::expectPart(FlashPart::Gd25q128,
                                    FlashPart::Gd25q128));
}

// uses-cert: stamp GOLD 929A-A445-04A0-C9EA
TEST(ExpectPart, RefusesTheSwappedPart)
{
    EXPECT_EQ(storage::expectPart(FlashPart::W25q16jw, FlashPart::Gd25q128)
                  .error(),
              PlatformError::BadArgument);
}

// uses-cert: stamp GOLD 8AED-0000-FB59-E5D6
TEST(ExpectPart, ReportsAnAbsentPartAsNack)
{
    EXPECT_EQ(storage::expectPart(FlashPart::Absent, FlashPart::Gd25q128)
                  .error(),
              PlatformError::Nack);
}

// uses-cert: stamp GOLD 89A0-7AAD-7101-159A
TEST(ExpectPart, NeverAcceptsAPartThatWasNotRead)
{
    EXPECT_FALSE(storage::expectPart(FlashPart::Absent, FlashPart::Absent));
    EXPECT_FALSE(storage::expectPart(FlashPart::Unknown,
                                     FlashPart::Unknown));
}

// uses-cert: stamp GOLD 5975-12A1-AF52-A620
TEST(FlashVerdict, PassesOnlyTheWantedPart)
{
    const auto got = verdictOf(storage_test::kGd25q128Answer);
    EXPECT_EQ(got.verdict, Verdict::Pass);
    EXPECT_EQ(got.reason, FlashReason::None);
}

// uses-cert: stamp GOLD 2A7F-AE0A-61A9-BC47
TEST(FlashVerdict, NamesWhyItFails)
{
    const auto silent = verdictOf(storage_test::kHighAnswer);
    EXPECT_EQ(silent.verdict, Verdict::Fail);
    EXPECT_EQ(silent.reason, FlashReason::Absent);
}

// uses-cert: stamp GOLD 285D-F169-AD08-6B45
TEST(FlashVerdict, CarriesTheBytesOfAnUnknownId)
{
    expectFailWithBytes(
        storage_test::kStrangerAnswer, FlashReason::UnknownPart);
    expectFailWithBytes(
        storage_test::kW25q16jwImAnswer, FlashReason::UnknownPart);
}

// uses-cert: stamp GOLD 6460-B20E-4894-0DB6
TEST(FlashVerdict, TellsASwappedPartApartAndCarriesItsBytes)
{
    expectFailWithBytes(
        storage_test::kW25q16jwAnswer, FlashReason::WrongPart);
    expectFailWithBytes(
        storage_test::kW25q128jvAnswer, FlashReason::WrongPart);
}

// uses-cert: stamp GOLD 2E3A-7E20-C300-438A
TEST(FlashIds, TableHoldsExactlyTheThreeParts)
{
    ASSERT_EQ(storage::kFlashIds.size(), storage_test::kKnownPartCount);
    for (const storage::FlashIdEntry& entry : storage::kFlashIds) {
        EXPECT_EQ(storage::identify(entry.id), entry.part);
    }
}

// uses-cert: stamp GOLD 28C3-9522-F1B8-D3ED
TEST(FlashDiagVerdict, PassesTheAlternativePartOfU3)
{
    const storage::FlashVerdict got = storage::diagVerdict(
        storage::parseJedecId(storage_test::kW25q128jvAnswer),
        storage_test::kU3Parts);
    EXPECT_EQ(got.verdict, Verdict::Pass);
    EXPECT_EQ(got.reason, FlashReason::None);
}

// uses-cert: stamp GOLD 7132-87F0-4A69-24C0
TEST(FlashDiagVerdict, FailsTheLowVoltagePartAmongTheU3Parts)
{
    const storage::FlashVerdict got = storage::diagVerdict(
        storage::parseJedecId(storage_test::kW25q16jwAnswer),
        storage_test::kU3Parts);
    EXPECT_EQ(got.verdict, Verdict::Fail);
    EXPECT_EQ(got.reason, FlashReason::WrongPart);
}

// uses-cert: stamp GOLD 068B-2426-2856-5F04
TEST(FlashDiagVerdict, NoAcceptedPartNeverPasses)
{
    const storage::FlashVerdict got = storage::diagVerdict(
        storage::parseJedecId(storage_test::kGd25q128Answer), {});
    EXPECT_EQ(got.verdict, Verdict::Fail);
}

}  // namespace
