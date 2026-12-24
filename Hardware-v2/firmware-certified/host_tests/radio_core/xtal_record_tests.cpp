// uses-cert: stamp-file GOLD E499-974B-B23F-A5F9
/// @file
/// Tests of the two crystal records.

#include <gtest/gtest.h>

#include <vector>

#include "core/crc32.hpp"
#include "radio/radio_constants.hpp"
#include "radio/xtal_record.hpp"
#include "xtal_record_values.hpp"
#include "xtal_test_constants.hpp"

namespace {

/// The NVS image with one byte changed.
// uses-cert: stamp GOLD 15E2-854A-0566-F96B
std::vector<std::uint8_t> spoiled(std::size_t at, std::uint8_t value)
{
    std::vector<std::uint8_t> image(radio_test::kRecordImage.begin(),
                                    radio_test::kRecordImage.end());
    image[at] = value;
    return image;
}

/// The NVS image of another version, with the CRC of its own bytes.
// uses-cert: stamp GOLD 4556-799B-EC41-24C0
std::vector<std::uint8_t> resealed(std::uint8_t version)
{
    auto image = spoiled(radio_test::kSpoiledVersionAt, version);
    std::uint32_t crc =
        core::crc32(std::span(image).first(radio::kXtalCrcAt));
    for (std::size_t i = radio::kXtalCrcAt; i < image.size(); ++i) {
        image[i] = static_cast<std::uint8_t>(crc);
        crc >>= radio::kBitsPerByte;
    }
    return image;
}

/// The legacy record with one byte changed.
// uses-cert: stamp GOLD 0282-6F8E-CF91-72F0
radio::RecordRead legacyWith(std::size_t at, std::uint8_t value)
{
    auto image = radio_test::kLegacyImage;
    image[at] = value;
    return radio::decodeLegacyXtal(image);
}

}  // namespace

// uses-cert: stamp GOLD AD47-FE48-B9DD-7653
TEST(XtalRecord, EncodesTheDocumentedBytes)
{
    const auto bytes = radio::encodeXtalRecord(radio_test::kRecordParams);
    EXPECT_EQ(bytes, radio_test::kRecordImage);
}

// uses-cert: stamp GOLD 055B-E934-E704-DA74
TEST(XtalRecord, DecodesWhatItEncodes)
{
    const auto read = radio::decodeXtalRecord(radio_test::kRecordImage);
    EXPECT_EQ(read.state(), radio::RecordState::Valid);
    EXPECT_EQ(read.params(), radio_test::kRecordParams);
}

// uses-cert: stamp GOLD 0A3C-B0D2-112C-E04B
TEST(XtalRecord, RefusesAWrongLength)
{
    const auto shorter =
        std::span(radio_test::kRecordImage).first(radio_test::kSpoiledCrcAt);
    const auto read = radio::decodeXtalRecord(shorter);
    EXPECT_EQ(read.state(), radio::RecordState::Corrupt);
    EXPECT_FALSE(read.params().has_value());
}

// uses-cert: stamp GOLD E8F3-AC67-695D-E65D
TEST(XtalRecord, RefusesAnotherVersion)
{
    const auto read = radio::decodeXtalRecord(spoiled(
        radio_test::kSpoiledVersionAt, radio_test::kFutureVersion));
    EXPECT_EQ(read.state(), radio::RecordState::Corrupt);
}

// uses-cert: stamp GOLD 4AD2-E90C-69C7-EF4A
TEST(XtalRecord, RefusesAWrongCrc)
{
    const std::size_t at = radio_test::kSpoiledCrcAt;
    const auto flipped = static_cast<std::uint8_t>(
        ~radio_test::kRecordImage[at]);
    const auto read = radio::decodeXtalRecord(spoiled(at, flipped));
    EXPECT_EQ(read.state(), radio::RecordState::Corrupt);
}

// uses-cert: stamp GOLD 167E-4853-4237-0EA2
TEST(XtalRecord, ReadsTheBigEndianLegacyRecord)
{
    const auto read = radio::decodeLegacyXtal(radio_test::kLegacyImage);
    EXPECT_EQ(read.state(), radio::RecordState::Valid);
    EXPECT_EQ(read.params(), radio_test::kRecordParams);
}

// uses-cert: stamp GOLD 71A8-28D7-646B-F9BC
TEST(XtalRecord, TakesAnErasedEepromAsAbsent)
{
    const auto read = radio::decodeLegacyXtal(radio_test::kErasedLegacy);
    EXPECT_EQ(read.state(), radio::RecordState::Absent);
}

// uses-cert: stamp GOLD E149-196F-42BC-3337
TEST(XtalRecord, RefusesLegacyValuesOutOfRange)
{
    EXPECT_EQ(legacyWith(0, radio_test::kBiasPastRange).state(),
              radio::RecordState::Corrupt);
    EXPECT_EQ(legacyWith(1, radio_test::kTrimPastRange).state(),
              radio::RecordState::Corrupt);
    EXPECT_EQ(legacyWith(2, radio_test::kTrimPastRange).state(),
              radio::RecordState::Corrupt);
}

// uses-cert: stamp GOLD 3462-B8D0-D069-F408
TEST(XtalRecord, ValidIsNotAReasonToFail)
{
    const auto read = radio::RecordRead::failed(radio::RecordState::Valid);
    EXPECT_EQ(read.state(), radio::RecordState::Corrupt);
}

// uses-cert: stamp GOLD 1AF7-2003-196F-45DF
TEST(XtalRecord, RefusesAnotherVersionWithItsOwnValidCrc)
{
    const auto read = radio::decodeXtalRecord(
        resealed(radio_test::kFutureVersion));
    EXPECT_EQ(read.state(), radio::RecordState::Corrupt);
    EXPECT_EQ(radio::decodeXtalRecord(
                  resealed(radio::kXtalRecordVersion))
                  .state(),
              radio::RecordState::Valid);
}
