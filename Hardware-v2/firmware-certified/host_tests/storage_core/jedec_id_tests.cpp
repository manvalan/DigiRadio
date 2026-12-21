// uses-cert: stamp-file GOLD D8E4-9FE2-62DB-EA18
/// @file
/// Host tests of the flash identity and of its diagnostic verdict.

#include <gtest/gtest.h>

#include "storage/jedec_id.hpp"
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

/// Expects the verdict of a part where a GD25Q128 is wanted.
// uses-cert: stamp GOLD DF27-8CF0-DCDB-25DA
void expectVerdict(FlashPart actual, Verdict verdict, FlashReason reason)
{
    const storage::FlashVerdict got =
        storage::diagVerdict(actual, FlashPart::Gd25q128);
    EXPECT_EQ(got.verdict, verdict);
    EXPECT_EQ(got.reason, reason);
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

// uses-cert: stamp GOLD 32B5-842D-C5CC-6B3F
TEST(FlashVerdict, PassesOnlyTheWantedPart)
{
    expectVerdict(FlashPart::Gd25q128, Verdict::Pass, FlashReason::None);
}

// uses-cert: stamp GOLD FDA2-77CB-0D9C-9CB3
TEST(FlashVerdict, NamesWhyItFails)
{
    expectVerdict(FlashPart::Absent, Verdict::Fail, FlashReason::Absent);
    expectVerdict(FlashPart::Unknown, Verdict::Fail,
                  FlashReason::UnknownPart);
    expectVerdict(FlashPart::W25q16jw, Verdict::Fail,
                  FlashReason::WrongPart);
    expectVerdict(FlashPart::W25q128jv, Verdict::Fail,
                  FlashReason::WrongPart);
}

}  // namespace
