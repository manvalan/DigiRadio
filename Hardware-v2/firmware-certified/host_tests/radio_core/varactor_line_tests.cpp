// uses-cert: stamp-file GOLD AE96-2B01-9AEC-D583
/// @file
/// Host tests of the DAB varactor line, its record and its choice.

#include <algorithm>
#include <array>
#include <cstdint>

#include <gtest/gtest.h>

#include "fake_varactor_store.hpp"
#include "radio/varactor_line.hpp"
#include "varactor_test_constants.hpp"

namespace {

using radio::RecordState;
using radio::VaractorOrigin;

/// The line of board 1.
// uses-cert: stamp GOLD DCF3-5C52-85EB-5856
radio::VaractorLine boardLine()
{
    return *radio::VaractorLine::make(
        {radio_test::kBoardSlope, radio_test::kBoardIntercept});
}

/// The record of board 1 as bytes a test may spoil.
// uses-cert: stamp GOLD C252-5E89-16B7-7F49
std::array<std::uint8_t, radio_test::kBoardRecord.size()> boardBytes()
{
    return radio_test::kBoardRecord;
}

}  // namespace

/// The factory line is the curve of board 1 on 29/12 and fits the band.
// uses-cert: stamp GOLD 9151-C0E8-F5E7-D32D
TEST(VaractorLine, FactoryIsTheLineOfBoard1)
{
    const radio::VaractorCodes codes = radio::VaractorLine::factory().codes();
    EXPECT_EQ(codes.slope, radio_test::kFactorySlope);
    EXPECT_EQ(codes.intercept, radio_test::kFactoryIntercept);
    EXPECT_TRUE(radio::VaractorLine::make(codes).has_value());
}

/// A line out of 1-128 somewhere in Band III is refused.
// uses-cert: stamp GOLD 0D22-5085-FF3F-556A
TEST(VaractorLine, RefusesALineOutOfTheBand)
{
    EXPECT_EQ(radio::VaractorLine::make(
                  {radio_test::kSteepSlope, radio_test::kSteepIntercept})
                  .error(),
              radio::CurveError::OutOfLimits);
}

/// A line is written with its version and CRC, and read back.
// uses-cert: stamp GOLD 7DB0-9AF7-36C0-13D9
TEST(VaractorRecord, KeepsTheLineWithVersionAndCrc)
{
    const auto record = radio::encodeVaractorRecord(boardLine());
    EXPECT_TRUE(std::ranges::equal(record, radio_test::kBoardRecord));
    const radio::VaractorRead read = radio::decodeVaractorRecord(record);
    EXPECT_EQ(read.state, RecordState::Valid);
    EXPECT_EQ(read.line, boardLine());
}

/// A wrong CRC, version or length is Corrupt.
// uses-cert: stamp GOLD 154B-BD9E-485E-5E0D
TEST(VaractorRecord, RefusesASpoiltRecord)
{
    auto crc = boardBytes();
    ++crc[radio_test::kRecordCrcAt];
    EXPECT_EQ(radio::decodeVaractorRecord(crc).state, RecordState::Corrupt);
    auto version = boardBytes();
    version[radio_test::kRecordVersionAt] = radio_test::kOtherVersion;
    EXPECT_EQ(radio::decodeVaractorRecord(version).state,
              RecordState::Corrupt);
    const auto whole = boardBytes();
    EXPECT_EQ(radio::decodeVaractorRecord(
                  std::span(whole).first(radio_test::kRecordCrcAt))
                  .state,
              RecordState::Corrupt);
}

/// A record of another version is Corrupt even when its CRC is right.
// uses-cert: stamp GOLD 4DA2-BCCA-CFC5-9AB8
TEST(VaractorRecord, RefusesAnotherVersionWithItsCrc)
{
    EXPECT_EQ(
        radio::decodeVaractorRecord(radio_test::kOtherVersionRecord).state,
        RecordState::Corrupt);
}

/// A sound record of a line out of the band is Corrupt.
// uses-cert: stamp GOLD 0750-9632-01E9-57A8
TEST(VaractorRecord, RefusesASoundRecordOfABadLine)
{
    EXPECT_EQ(radio::decodeVaractorRecord(radio_test::kSteepRecord).state,
              RecordState::Corrupt);
}

/// A valid record is used.
// uses-cert: stamp GOLD 4558-B836-49D6-4CD1
TEST(VaractorResolver, UsesAValidRecord)
{
    radio_test::FakeVaractorStore store;
    store.held = {RecordState::Valid, boardLine()};
    const auto resolved = radio::VaractorResolver(store).resolve();
    EXPECT_EQ(resolved.line, boardLine());
    EXPECT_EQ(resolved.origin, VaractorOrigin::Nvs);
}

/// A record with a wrong CRC or version gives the factory line.
// uses-cert: stamp GOLD 4697-5268-0BFF-018C
TEST(VaractorResolver, FallsBackOnTheFactoryLine)
{
    radio_test::FakeVaractorStore store;
    auto spoilt = boardBytes();
    ++spoilt[radio_test::kRecordCrcAt];
    store.held = radio::decodeVaractorRecord(spoilt);
    const auto resolved = radio::VaractorResolver(store).resolve();
    EXPECT_EQ(resolved.line, radio::VaractorLine::factory());
    EXPECT_EQ(resolved.origin, VaractorOrigin::Factory);
    EXPECT_EQ(resolved.nvs, RecordState::Corrupt);
}

/// An offset (VARM 0) is a line like the others: kept, read back and used
/// from the record.
// uses-cert: stamp GOLD C63C-017D-A4B9-8EC3
TEST(VaractorRecord, KeepsAnOffset)
{
    const auto offset =
        radio::VaractorLine::make({0, radio_test::kOffsetIntercept});
    ASSERT_TRUE(offset.has_value());
    radio_test::FakeVaractorStore store;
    store.held = radio::decodeVaractorRecord(
        radio::encodeVaractorRecord(*offset));
    const auto resolved = radio::VaractorResolver(store).resolve();
    EXPECT_EQ(resolved.nvs, RecordState::Valid);
    EXPECT_EQ(resolved.line, *offset);
    EXPECT_EQ(resolved.origin, VaractorOrigin::Nvs);
}
