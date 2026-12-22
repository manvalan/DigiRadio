// uses-cert: stamp-file GOLD 8AE7-CF41-D995-2F98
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
// uses-cert: stamp GOLD D589-290B-2637-24DC
std::vector<std::uint8_t> spoiled(std::size_t at, std::uint8_t value)
{
    std::vector<std::uint8_t> image(radio_test::kRecordImage.begin(),
                                    radio_test::kRecordImage.end());
    image[at] = value;
    return image;
}

/// The NVS image of another version, with the CRC of its own bytes.
// uses-cert: stamp GOLD 3248-4ECD-F33B-8912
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
// uses-cert: stamp GOLD 7422-6A52-CCCB-5468
radio::RecordRead legacyWith(std::size_t at, std::uint8_t value)
{
    auto image = radio_test::kLegacyImage;
    image[at] = value;
    return radio::decodeLegacyXtal(image);
}

}  // namespace

// uses-cert: stamp GOLD 67FF-E65B-D7DF-46E8
TEST(XtalRecord, EncodesTheDocumentedBytes)
{
    const auto bytes = radio::encodeXtalRecord(radio_test::kRecordParams);
    EXPECT_EQ(bytes, radio_test::kRecordImage);
}

// uses-cert: stamp GOLD E9A8-F550-5DF1-984E
TEST(XtalRecord, DecodesWhatItEncodes)
{
    const auto read = radio::decodeXtalRecord(radio_test::kRecordImage);
    EXPECT_EQ(read.state(), radio::RecordState::Valid);
    EXPECT_EQ(read.params(), radio_test::kRecordParams);
}

// uses-cert: stamp GOLD 5C54-DBC1-5744-F3FC
TEST(XtalRecord, RefusesAWrongLength)
{
    const auto shorter =
        std::span(radio_test::kRecordImage).first(radio_test::kSpoiledCrcAt);
    const auto read = radio::decodeXtalRecord(shorter);
    EXPECT_EQ(read.state(), radio::RecordState::Corrupt);
    EXPECT_FALSE(read.params().has_value());
}

// uses-cert: stamp GOLD 971B-83D8-ED18-8931
TEST(XtalRecord, RefusesAnotherVersion)
{
    const auto read = radio::decodeXtalRecord(spoiled(
        radio_test::kSpoiledVersionAt, radio_test::kFutureVersion));
    EXPECT_EQ(read.state(), radio::RecordState::Corrupt);
}

// uses-cert: stamp GOLD 85AB-CD1B-FE3E-32D7
TEST(XtalRecord, RefusesAWrongCrc)
{
    const std::size_t at = radio_test::kSpoiledCrcAt;
    const auto flipped = static_cast<std::uint8_t>(
        ~radio_test::kRecordImage[at]);
    const auto read = radio::decodeXtalRecord(spoiled(at, flipped));
    EXPECT_EQ(read.state(), radio::RecordState::Corrupt);
}

// uses-cert: stamp GOLD E256-3FE1-FA49-5A57
TEST(XtalRecord, ReadsTheBigEndianLegacyRecord)
{
    const auto read = radio::decodeLegacyXtal(radio_test::kLegacyImage);
    EXPECT_EQ(read.state(), radio::RecordState::Valid);
    EXPECT_EQ(read.params(), radio_test::kRecordParams);
}

// uses-cert: stamp GOLD 36FE-D100-A4E1-E422
TEST(XtalRecord, TakesAnErasedEepromAsAbsent)
{
    const auto read = radio::decodeLegacyXtal(radio_test::kErasedLegacy);
    EXPECT_EQ(read.state(), radio::RecordState::Absent);
}

// uses-cert: stamp GOLD C52D-316D-BF3C-9973
TEST(XtalRecord, RefusesLegacyValuesOutOfRange)
{
    EXPECT_EQ(legacyWith(0, radio_test::kBiasPastRange).state(),
              radio::RecordState::Corrupt);
    EXPECT_EQ(legacyWith(1, radio_test::kTrimPastRange).state(),
              radio::RecordState::Corrupt);
    EXPECT_EQ(legacyWith(2, radio_test::kTrimPastRange).state(),
              radio::RecordState::Corrupt);
}

// uses-cert: stamp GOLD D77E-354E-FE62-5514
TEST(XtalRecord, ValidIsNotAReasonToFail)
{
    const auto read = radio::RecordRead::failed(radio::RecordState::Valid);
    EXPECT_EQ(read.state(), radio::RecordState::Corrupt);
}

// uses-cert: stamp GOLD C746-B2E9-E598-0D37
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
