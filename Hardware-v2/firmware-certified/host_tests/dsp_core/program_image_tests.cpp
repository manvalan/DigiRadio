// uses-cert: stamp-file GOLD 5E47-1BC5-4982-8A1B
/// @file
/// Host tests of the DSP program image: synthetic cases and the real file.

#include <gtest/gtest.h>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <string_view>
#include <vector>

#include "dsp/dsp_image_constants.hpp"
#include "dsp/program_image.hpp"
#include "dsp_test_constants.hpp"

namespace {

using Buffer = std::vector<std::uint8_t>;

/// A writable copy of the valid synthetic image.
// uses-cert: stamp GOLD 91E6-E21C-7E1B-55CB
Buffer validImage()
{
    return {dsp::test::kValidImage.begin(), dsp::test::kValidImage.end()};
}

/// An image with one write of zeros.
// uses-cert: stamp GOLD BC67-77D5-FFDD-6C40
Buffer oneWrite(const dsp::test::WriteCase& write)
{
    Buffer image{
        dsp::test::kOneRecordHead.begin(), dsp::test::kOneRecordHead.end()};
    for (const std::uint16_t field : {write.address, write.bytes}) {
        image.push_back(static_cast<std::uint8_t>(field >> dsp::kByteBits));
        image.push_back(static_cast<std::uint8_t>(field & dsp::kByteMask));
    }
    image.resize(image.size() + write.bytes);
    return image;
}

/// True when the parser refuses the bytes as a bad image.
// uses-cert: stamp GOLD F385-F1D0-82B7-D393
bool refused(const Buffer& bytes)
{
    const auto image = dsp::ProgramImage::parse(bytes);
    return !image && image.error() == dsp::DspError::BadImage;
}

/// The committed image of program v5.
// uses-cert: stamp GOLD 86E6-F1C5-ED73-39B3
Buffer committedImage()
{
    std::ifstream file{DSP_PROGRAM_V5_PATH, std::ios::binary};
    return {std::istreambuf_iterator<char>{file}, {}};
}

}  // namespace

/// Both records come back with kind, address and data.
// uses-cert: stamp GOLD 6170-0EAC-D8A9-97BC
TEST(ProgramImage, ValidImageGivesItsRecords)
{
    const Buffer bytes = validImage();
    const auto image = dsp::ProgramImage::parse(bytes);
    ASSERT_TRUE(image);
    ASSERT_EQ(image->records().size(), dsp::test::kValidRecords);
    const dsp::ImageRecord& write = image->records()[0];
    EXPECT_EQ(write.kind, dsp::RecordKind::Write);
    EXPECT_EQ(write.address, dsp::test::kPllCtrl0Address);
    EXPECT_EQ(write.data.back(), dsp::test::kPllCtrl0PowerOn);
}

/// A delay record keeps the count of the export as its data.
// uses-cert: stamp GOLD F70F-5037-2F90-1CFE
TEST(ProgramImage, DelayRecordKeepsItsCount)
{
    const Buffer bytes = validImage();
    const auto image = dsp::ProgramImage::parse(bytes);
    ASSERT_TRUE(image);
    const dsp::ImageRecord& delay = image->records()[1];
    EXPECT_EQ(delay.kind, dsp::RecordKind::Delay);
    EXPECT_EQ(delay.data.back(), dsp::test::kValidDelayCount);
}

/// One wrong byte of header or record refuses the whole image.
// uses-cert: stamp GOLD 9F76-CFB1-D2D7-BED1
TEST(ProgramImage, RefusesEveryWrongByte)
{
    for (const dsp::test::Patch& patch : dsp::test::kBadPatches) {
        Buffer bytes = validImage();
        bytes[patch.offset] = patch.value;
        EXPECT_TRUE(refused(bytes)) << patch.offset;
    }
}

/// An image cut anywhere, in the header or in a record, is refused.
// uses-cert: stamp GOLD 3A82-F421-F9D9-BEDB
TEST(ProgramImage, RefusesEveryTruncation)
{
    Buffer bytes = validImage();
    while (!bytes.empty()) {
        bytes.pop_back();
        EXPECT_TRUE(refused(bytes)) << bytes.size();
    }
}

/// Bytes after the last record are not ignored.
// uses-cert: stamp GOLD ADCA-6534-09D6-010C
TEST(ProgramImage, RefusesTrailingBytes)
{
    Buffer bytes = validImage();
    bytes.push_back(0);
    EXPECT_TRUE(refused(bytes));
}

/// Writes up to the last word of every zone pass.
// uses-cert: stamp GOLD 1B30-4761-0181-E293
TEST(ProgramImage, AcceptsWritesInsideTheZones)
{
    for (const dsp::test::WriteCase& write : dsp::test::kAllowedWrites) {
        const Buffer bytes = oneWrite(write);
        EXPECT_TRUE(dsp::ProgramImage::parse(bytes)) << write.address;
    }
}

/// Writes elsewhere, past a zone end or of half words are refused.
// uses-cert: stamp GOLD 4826-84B5-A0D1-285D
TEST(ProgramImage, RefusesWritesOutsideTheZones)
{
    for (const dsp::test::WriteCase& write : dsp::test::kRefusedWrites) {
        EXPECT_TRUE(refused(oneWrite(write))) << write.address;
    }
}

/// The committed file is the one whose digest the firmware names.
// uses-cert: stamp GOLD 044A-0C51-DAB7-7E67
TEST(ProgramImage, CommittedFileHasTheExpectedDigest)
{
    EXPECT_EQ(std::string_view{DSP_PROGRAM_V5_SHA256}, dsp::kImageV5Sha256);
}

/// The committed program v5 parses, with every step of the export.
// uses-cert: stamp GOLD 0B3B-DA63-CF01-38F1
TEST(ProgramImage, CommittedFileParsesWithEveryStep)
{
    const Buffer bytes = committedImage();
    const auto image = dsp::ProgramImage::parse(bytes);
    ASSERT_TRUE(image);
    EXPECT_EQ(image->records().size(), dsp::test::kV5Records);
    const auto delays = std::ranges::count(
        image->records(), dsp::RecordKind::Delay, &dsp::ImageRecord::kind);
    EXPECT_EQ(static_cast<std::size_t>(delays), dsp::test::kV5Delays);
}
