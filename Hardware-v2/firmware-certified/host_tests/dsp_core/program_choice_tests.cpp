// uses-cert: stamp-file GOLD 8F47-D0D3-5F10-23FD
/// @file
/// Tests of the choice between the program of U3 and the internal one.

#include "dsp/program_choice.hpp"

#include <gtest/gtest.h>

#include <algorithm>

#include "program_bytes_fake.hpp"
#include "program_file_test_constants.hpp"

namespace {

using dsp::ProgramFileDefect;
using dsp::ProgramSource;
using dsp::test::Buffer;
using dsp::test::FakeProgramBytes;

/// The choice between two fake places.
// uses-cert: stamp GOLD 9623-78E8-C24F-5B3D
struct Choice : ::testing::Test {
    FakeProgramBytes u3{dsp::test::committedFile()};
    FakeProgramBytes internal{dsp::test::committedImage()};
    dsp::ProgramChoice choice{u3, internal, dsp::kFirmwareProgramIdentity};

    /// Chooses and expects the internal program because of this defect.
    // uses-cert: stamp GOLD 3245-6722-0A25-8391
    void expectInternalBecause(ProgramFileDefect defect)
    {
        choice.choose();
        ASSERT_TRUE(choice.provenance());
        EXPECT_EQ(choice.provenance()->source, ProgramSource::Internal);
        EXPECT_EQ(choice.provenance()->reason, defect);
        ASSERT_TRUE(choice.image());
        EXPECT_TRUE(refersTo(internal.held));
    }

    /// True when the chosen image lives in these bytes.
    // uses-cert: stamp GOLD 5322-6563-748A-7515
    [[nodiscard]] bool refersTo(const Buffer& bytes) const
    {
        const std::uint8_t* data =
            choice.image()->records().front().data.data();
        return data >= bytes.data() && data < bytes.data() + bytes.size();
    }
};

// uses-cert: stamp GOLD D397-D08B-5A64-341D
TEST_F(Choice, SaysNothingBeforeChoosing)
{
    EXPECT_FALSE(choice.image());
    EXPECT_FALSE(choice.provenance());
}

// uses-cert: stamp GOLD DBDB-3F47-4360-6DD4
TEST_F(Choice, TakesAGoodFileOfU3)
{
    choice.choose();
    ASSERT_TRUE(choice.provenance());
    EXPECT_EQ(choice.provenance()->source, ProgramSource::U3);
    EXPECT_FALSE(choice.provenance()->reason);
    ASSERT_TRUE(choice.image());
    EXPECT_TRUE(refersTo(u3.held));
}

// uses-cert: stamp GOLD 4A5A-450F-D42F-4601
TEST_F(Choice, FallsBackWhenTheBytesCannotBeRead)
{
    for (const auto defect : {ProgramFileDefect::VolumeNotReady,
             ProgramFileDefect::Absent, ProgramFileDefect::ReadError,
             ProgramFileDefect::BadLength}) {
        u3.defect = defect;
        expectInternalBecause(defect);
    }
}

// uses-cert: stamp GOLD 724F-7330-B655-20E8
TEST_F(Choice, FallsBackOnAWrongHeader)
{
    u3.held.front() ^= dsp::test::kFlippedBit;
    expectInternalBecause(ProgramFileDefect::BadHeader);
}

// uses-cert: stamp GOLD E506-FB76-08E0-1F84
TEST_F(Choice, FallsBackOnAShortFile)
{
    u3.held.pop_back();
    expectInternalBecause(ProgramFileDefect::BadLength);
}

// uses-cert: stamp GOLD A778-23AF-30B2-BCDE
TEST_F(Choice, FallsBackOnAnotherProgram)
{
    u3.held[dsp::test::kFileIdentityAt] ^= dsp::test::kFlippedBit;
    expectInternalBecause(ProgramFileDefect::OtherProgram);
}

// uses-cert: stamp GOLD 8A60-CB4C-F40B-19BA
TEST_F(Choice, FallsBackOnAChangedByte)
{
    u3.held.back() ^= dsp::test::kFlippedBit;
    expectInternalBecause(ProgramFileDefect::BadCrc);
}

// uses-cert: stamp GOLD 3486-C5D7-E224-D191
TEST_F(Choice, FallsBackOnAnImageThatDoesNotParse)
{
    u3.held = dsp::test::fileOf(
        Buffer(dsp::test::kFileNumberSize, dsp::test::kFillerByte));
    expectInternalBecause(ProgramFileDefect::BadImage);
}

// uses-cert: stamp GOLD 5DE2-126A-6394-92FB
TEST_F(Choice, HasNoImageWhenBothAreBad)
{
    u3.defect = ProgramFileDefect::Absent;
    internal.held.front() ^= dsp::test::kFlippedBit;
    choice.choose();
    EXPECT_FALSE(choice.image());
    ASSERT_TRUE(choice.provenance());
    EXPECT_EQ(choice.provenance()->source, ProgramSource::Internal);
    EXPECT_EQ(choice.provenance()->reason, ProgramFileDefect::Absent);
}

// uses-cert: stamp GOLD 2FAE-326E-4A1D-C92B
TEST_F(Choice, HasNoImageWhenTheInternalBytesCannotBeRead)
{
    u3.defect = ProgramFileDefect::Absent;
    internal.defect = ProgramFileDefect::ReadError;
    choice.choose();
    EXPECT_FALSE(choice.image());
}

// uses-cert: stamp GOLD 4B02-6554-9E4E-499D
TEST_F(Choice, ForgetsTheEarlierImageWhenBothTurnBad)
{
    choice.choose();
    u3.defect = ProgramFileDefect::Absent;
    internal.defect = ProgramFileDefect::ReadError;
    choice.choose();
    EXPECT_FALSE(choice.image());
}

// uses-cert: stamp GOLD 54FB-3743-C00A-0649
TEST(ProgramSourceText, NamesTheSources)
{
    EXPECT_EQ(dsp::healthText(ProgramSource::U3), "u3");
    EXPECT_EQ(dsp::healthText(ProgramSource::Internal), "internal");
}

// uses-cert: stamp GOLD 6690-2CC1-6E9A-4948
TEST(ProgramSourceText, NamesTheEightDefects)
{
    using enum ProgramFileDefect;
    EXPECT_EQ(dsp::healthText(VolumeNotReady), "volume_not_ready");
    EXPECT_EQ(dsp::healthText(Absent), "absent");
    EXPECT_EQ(dsp::healthText(ReadError), "read_error");
    EXPECT_EQ(dsp::healthText(BadLength), "bad_length");
    EXPECT_EQ(dsp::healthText(BadHeader), "bad_header");
    EXPECT_EQ(dsp::healthText(OtherProgram), "other_program");
    EXPECT_EQ(dsp::healthText(BadCrc), "bad_crc");
    EXPECT_EQ(dsp::healthText(BadImage), "bad_image");
}

}  // namespace
