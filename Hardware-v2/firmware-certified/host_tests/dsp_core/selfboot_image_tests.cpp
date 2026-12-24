// uses-cert: stamp-file GOLD E37D-A559-0845-7BFC
/// @file
/// Host tests of the self boot image and of the U14 words.

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>

#include "dsp/program_image.hpp"
#include "dsp/selfboot_image.hpp"
#include "u14_test_constants.hpp"
#include "u14_test_data.hpp"

namespace {

using dsp::SelfBootImage;
using dsp::test::Buffer;

/// The committed image with one byte changed.
// uses-cert: stamp GOLD 506E-3D27-4BFB-7A44
Buffer damagedAt(std::size_t at)
{
    Buffer bytes = dsp::test::committedSelfBoot();
    bytes[at] = static_cast<std::uint8_t>(bytes[at] + 1);
    return bytes;
}

/// The download image of the program the self boot image holds: v5.
// uses-cert: stamp GOLD ECA9-330A-1D11-35B1
Buffer selfBootProgram()
{
    return dsp::test::fileBytes(SELFBOOT_PROGRAM_PATH);
}

}  // namespace

/// The committed image parses and is the file of the recorded digest.
// uses-cert: stamp GOLD D610-73CA-FA88-EF62
TEST(SelfBootImage, TheCommittedImageIsAccepted)
{
    const Buffer bytes = dsp::test::committedSelfBoot();
    const auto image = SelfBootImage::parse(bytes);
    ASSERT_TRUE(image);
    EXPECT_EQ(image->bytes().size(), dsp::kSelfBootImageBytes);
    EXPECT_EQ(dsp::kSelfBootV5Sha256, SELFBOOT_V5_SHA256);
}

/// The writer program is the recorded file and a valid program image.
// uses-cert: stamp GOLD 6F1F-3340-993B-B9FD
TEST(SelfBootImage, TheWriterProgramIsAValidImage)
{
    const Buffer bytes = dsp::test::committedWriter();
    EXPECT_TRUE(dsp::ProgramImage::parse(bytes));
    EXPECT_EQ(dsp::kWriterImageSha256, EEPROM_WRITER_SHA256);
}

/// The self boot image carries the program of the v5 export.
// uses-cert: stamp GOLD D6B3-6E46-47AE-3334
TEST(SelfBootImage, HoldsTheProgramOfTheV5Export)
{
    const Buffer download = selfBootProgram();
    const auto program = dsp::ProgramImage::parse(download);
    ASSERT_TRUE(program);
    const Buffer boot = dsp::test::committedSelfBoot();
    const auto found = std::ranges::find_if(
        program->records(), [](const dsp::ImageRecord& record) {
            return record.address == dsp::kProgramFirst;
        });
    ASSERT_NE(found, program->records().end());
    EXPECT_FALSE(std::ranges::search(boot, found->data).empty());
}

/// Sentinel, header, data and footer are all covered; so is the length.
// uses-cert: stamp GOLD 1EC0-7F24-D766-F54E
TEST(SelfBootImage, ADamagedImageIsRefused)
{
    for (const std::size_t at : {std::size_t{0}, dsp::test::kImageHeaderByte,
             dsp::test::kImageMiddleByte, dsp::test::kImageFooterByte}) {
        const Buffer bytes = damagedAt(at);
        EXPECT_FALSE(SelfBootImage::parse(bytes)) << at;
    }
    Buffer shorter = dsp::test::committedSelfBoot();
    shorter.pop_back();
    EXPECT_FALSE(SelfBootImage::parse(shorter));
    EXPECT_FALSE(SelfBootImage::parse({}));
}

/// An address is always inside the chip.
// uses-cert: stamp GOLD 9680-50B5-3210-5470
TEST(U14Words, AnAddressStaysInsideTheChip)
{
    using Offset = core::Size<core::bytes>;
    EXPECT_TRUE(dsp::U14Address::at(Offset{dsp::test::kU14LastAddress}));
    EXPECT_FALSE(dsp::U14Address::at(Offset{dsp::test::kU14PastAddress}));
    EXPECT_EQ(dsp::U14Address::first().offset().value(), 0);
}

/// The status bits have names; a floating line is no status.
// uses-cert: stamp GOLD A3CE-0362-19B8-5CAD
TEST(U14Words, TheStatusRegisterIsParsed)
{
    const auto status =
        dsp::U14Status::parse(std::byte{dsp::test::kStatusAllSet});
    ASSERT_TRUE(status);
    EXPECT_EQ(status->write, dsp::WriteState::Busy);
    EXPECT_EQ(status->latch, dsp::WriteLatch::Enabled);
    EXPECT_EQ(status->protection, dsp::Protection::Half);
    EXPECT_FALSE(
        dsp::U14Status::parse(std::byte{dsp::kU14StatusFloating}));
}
