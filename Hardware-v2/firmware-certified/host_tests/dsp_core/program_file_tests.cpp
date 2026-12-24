// uses-cert: stamp-file GOLD F6F6-51FD-8F67-268B
/// @file
/// Tests of the program file: header, identity and checks.

#include "dsp/program_file.hpp"

#include <gtest/gtest.h>

#include <algorithm>

#include "core/crc32.hpp"
#include "dsp/big_endian.hpp"
#include "program_file_test_constants.hpp"
#include "service_bench.hpp"

namespace {

using dsp::ProgramFileDefect;
using dsp::test::Buffer;

const dsp::ProgramIdentity kOther =
    *dsp::parseProgramIdentity(dsp::test::kOtherDigest);

/// A file holding the committed image, made for this firmware.
// uses-cert: stamp GOLD AA1D-B372-B504-41D1
Buffer goodFile()
{
    const Buffer image = dsp::test::committedImage();
    Buffer out(dsp::test::kFileHeaderSize + image.size());
    EXPECT_TRUE(dsp::makeProgramFile(
        image, dsp::kFirmwareProgramIdentity, out));
    return out;
}

/// The defect of the file, which must have one.
// uses-cert: stamp GOLD 006C-84C9-638C-7CC5
ProgramFileDefect defectOf(const Buffer& file)
{
    const auto parsed =
        dsp::parseProgramFile(file, dsp::kFirmwareProgramIdentity);
    EXPECT_FALSE(parsed.has_value());
    return parsed.error_or(ProgramFileDefect::Absent);
}

/// The number written at this place.
// uses-cert: stamp GOLD 7194-7DD1-22A5-15A3
std::uint32_t numberAt(const Buffer& file, std::size_t at)
{
    return dsp::readBigEndian(std::span{file}.subspan(
        at, dsp::test::kFileNumberSize));
}

// uses-cert: stamp GOLD 7A39-9EB6-EBE1-1BB7
TEST(ProgramIdentity, ComesFromTheDigestText)
{
    const auto bytes = kOther.bytes();
    EXPECT_EQ(bytes[0], 0);
    EXPECT_EQ(bytes[dsp::test::kOtherSecondAt],
              dsp::test::kOtherSecondByte);
    EXPECT_EQ(bytes.back(), dsp::test::kOtherLastByte);
    EXPECT_NE(kOther, dsp::kFirmwareProgramIdentity);
}

// uses-cert: stamp GOLD E5FA-A0BA-0761-0C74
TEST(ProgramIdentity, RefusesWhatIsNotADigest)
{
    EXPECT_FALSE(dsp::parseProgramIdentity(dsp::test::kShortDigest));
    EXPECT_FALSE(dsp::parseProgramIdentity(dsp::test::kNotHexDigest));
    EXPECT_FALSE(dsp::parseProgramIdentity(dsp::test::kNotHexLowDigest));
}

// uses-cert: stamp GOLD AEDF-6CD7-6902-6CE0
TEST(ProgramFile, GivesBackTheImage)
{
    const Buffer file = goodFile();
    const auto parsed =
        dsp::parseProgramFile(file, dsp::kFirmwareProgramIdentity);
    ASSERT_TRUE(parsed);
    EXPECT_TRUE(std::ranges::equal(*parsed, dsp::test::committedImage()));
}

// uses-cert: stamp GOLD 47E4-62B0-C5E4-B90F
TEST(ProgramFile, HasTheLayoutOfTheSpecification)
{
    const Buffer file = goodFile();
    const Buffer image = dsp::test::committedImage();
    EXPECT_TRUE(std::equal(dsp::test::kFileMagic.begin(),
        dsp::test::kFileMagic.end(), file.begin()));
    EXPECT_EQ(file[dsp::test::kFileVersionAt], 1);
    EXPECT_EQ(numberAt(file, dsp::test::kFileLengthAt), image.size());
    EXPECT_EQ(numberAt(file, dsp::test::kFileCrcAt), core::crc32(image));
    EXPECT_TRUE(std::ranges::equal(
        std::span{file}.subspan(dsp::test::kFileIdentityAt,
                                dsp::test::kFileIdentitySize),
        dsp::kFirmwareProgramIdentity.bytes()));
}

// uses-cert: stamp GOLD 28E1-492C-D6FA-EC4E
TEST(ProgramFile, ShorterThanTheHeaderIsBadLength)
{
    Buffer file = goodFile();
    file.resize(dsp::test::kFileHeaderSize - 1);
    EXPECT_EQ(defectOf(file), ProgramFileDefect::BadLength);
    EXPECT_EQ(defectOf(Buffer{}), ProgramFileDefect::BadLength);
}

// uses-cert: stamp GOLD D546-E1CF-7B31-8190
TEST(ProgramFile, WrongMagicOrVersionIsBadHeader)
{
    Buffer magic = goodFile();
    magic[0] ^= dsp::test::kFlippedBit;
    EXPECT_EQ(defectOf(magic), ProgramFileDefect::BadHeader);
    Buffer version = goodFile();
    version[dsp::test::kFileVersionAt] = dsp::test::kUnknownFileVersion;
    EXPECT_EQ(defectOf(version), ProgramFileDefect::BadHeader);
}

// uses-cert: stamp GOLD D70A-963D-3722-9A02
TEST(ProgramFile, TruncatedOrLongerIsBadLength)
{
    Buffer truncated = goodFile();
    truncated.pop_back();
    EXPECT_EQ(defectOf(truncated), ProgramFileDefect::BadLength);
    Buffer longer = goodFile();
    longer.push_back(0);
    EXPECT_EQ(defectOf(longer), ProgramFileDefect::BadLength);
}

// uses-cert: stamp GOLD 7D04-C367-31FB-66F6
TEST(ProgramFile, ImageAboveTheMaximumIsBadLength)
{
    Buffer file = goodFile();
    file.resize(dsp::test::kFileHeaderSize + dsp::test::kLargestImage + 1);
    dsp::writeBigEndian(std::span{file}.subspan(dsp::test::kFileLengthAt,
                            dsp::test::kFileNumberSize),
                        dsp::test::kLargestImage + 1);
    EXPECT_EQ(defectOf(file), ProgramFileDefect::BadLength);
}

// uses-cert: stamp GOLD 0B5D-5EAB-08BE-29F3
TEST(ProgramFile, ChangedImageByteIsBadCrc)
{
    Buffer file = goodFile();
    file.back() ^= dsp::test::kFlippedBit;
    EXPECT_EQ(defectOf(file), ProgramFileDefect::BadCrc);
}

// uses-cert: stamp GOLD 59AE-83E6-A13B-D833
TEST(ProgramFile, OtherProgramIsSaidBeforeTheCrc)
{
    Buffer file = goodFile();
    file[dsp::test::kFileIdentityAt] ^= dsp::test::kFlippedBit;
    EXPECT_EQ(defectOf(file), ProgramFileDefect::OtherProgram);
    file.back() ^= dsp::test::kFlippedBit;
    EXPECT_EQ(defectOf(file), ProgramFileDefect::OtherProgram);
}

// uses-cert: stamp GOLD 8F94-37D3-22A9-0969
TEST(MakeProgramFile, TakesTheLargestImageAndNoMore)
{
    Buffer image(dsp::test::kLargestImage, dsp::test::kFillerByte);
    Buffer out(dsp::test::kFileHeaderSize + image.size() + 1);
    const auto made = dsp::makeProgramFile(image, kOther, out);
    ASSERT_TRUE(made);
    EXPECT_EQ(made->size(), out.size() - 1);
    EXPECT_TRUE(dsp::parseProgramFile(*made, kOther));
    image.push_back(0);
    EXPECT_EQ(dsp::makeProgramFile(image, kOther, out).error(),
              ProgramFileDefect::BadLength);
}

// uses-cert: stamp GOLD D721-9696-884F-90DB
TEST(MakeProgramFile, RefusesABufferTooSmall)
{
    const Buffer image = dsp::test::committedImage();
    Buffer out(dsp::test::kFileHeaderSize + image.size() - 1);
    const auto made = dsp::makeProgramFile(image, kOther, out);
    ASSERT_FALSE(made);
    EXPECT_EQ(made.error(), ProgramFileDefect::BadLength);
}

}  // namespace
