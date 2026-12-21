// uses-cert: stamp-file GOLD EC99-2BBB-30C5-BAC0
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
// uses-cert: stamp GOLD 743D-0F79-D4C2-8E94
Buffer validImage()
{
    return {dsp::test::kValidImage.begin(), dsp::test::kValidImage.end()};
}

/// An image with one write of zeros.
// uses-cert: stamp GOLD 9ECF-3608-4079-10D4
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
// uses-cert: stamp GOLD E95C-E61B-D85C-BC7C
bool refused(const Buffer& bytes)
{
    const auto image = dsp::ProgramImage::parse(bytes);
    return !image && image.error() == dsp::DspError::BadImage;
}

/// The committed image of program v5.
// uses-cert: stamp GOLD F28A-F01C-30EE-279B
Buffer committedImage()
{
    std::ifstream file{DSP_PROGRAM_V5_PATH, std::ios::binary};
    return {std::istreambuf_iterator<char>{file}, {}};
}

}  // namespace

/// Both records come back with kind, address and data.
// uses-cert: stamp GOLD 4665-7639-DC1A-36B5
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
// uses-cert: stamp GOLD 2316-2A0D-F2C1-19D0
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
// uses-cert: stamp GOLD F6A8-A6A6-6189-166B
TEST(ProgramImage, RefusesEveryWrongByte)
{
    for (const dsp::test::Patch& patch : dsp::test::kBadPatches) {
        Buffer bytes = validImage();
        bytes[patch.offset] = patch.value;
        EXPECT_TRUE(refused(bytes)) << patch.offset;
    }
}

/// An image cut anywhere, in the header or in a record, is refused.
// uses-cert: stamp GOLD 2BA9-D9DD-8164-52B9
TEST(ProgramImage, RefusesEveryTruncation)
{
    Buffer bytes = validImage();
    while (!bytes.empty()) {
        bytes.pop_back();
        EXPECT_TRUE(refused(bytes)) << bytes.size();
    }
}

/// Bytes after the last record are not ignored.
// uses-cert: stamp GOLD 3F5D-7B92-FFAB-56F5
TEST(ProgramImage, RefusesTrailingBytes)
{
    Buffer bytes = validImage();
    bytes.push_back(0);
    EXPECT_TRUE(refused(bytes));
}

/// Writes up to the last word of every zone pass.
// uses-cert: stamp GOLD B0F3-8FFB-5343-82C5
TEST(ProgramImage, AcceptsWritesInsideTheZones)
{
    for (const dsp::test::WriteCase& write : dsp::test::kAllowedWrites) {
        const Buffer bytes = oneWrite(write);
        EXPECT_TRUE(dsp::ProgramImage::parse(bytes)) << write.address;
    }
}

/// Writes elsewhere, past a zone end or of half words are refused.
// uses-cert: stamp GOLD F8F0-DD54-3C53-A790
TEST(ProgramImage, RefusesWritesOutsideTheZones)
{
    for (const dsp::test::WriteCase& write : dsp::test::kRefusedWrites) {
        EXPECT_TRUE(refused(oneWrite(write))) << write.address;
    }
}

/// The committed file is the one whose digest the firmware names.
// uses-cert: stamp GOLD 6FCA-FBD4-FF55-3C5D
TEST(ProgramImage, CommittedFileHasTheExpectedDigest)
{
    EXPECT_EQ(std::string_view{DSP_PROGRAM_V5_SHA256}, dsp::kImageV5Sha256);
}

/// The committed program v5 parses, with every step of the export.
// uses-cert: stamp GOLD BB4B-04FE-3C86-1C96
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
