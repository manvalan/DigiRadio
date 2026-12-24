// uses-cert: stamp-file GOLD E9F0-E9A0-0009-470B
/// @file
/// Tests of the first fill of U3: the decision and the file prepared.

#include "dsp/program_seeder.hpp"

#include <gtest/gtest.h>

#include <algorithm>

#include "program_bytes_fake.hpp"

namespace {

using dsp::ProgramFileDefect;
using dsp::ProgramSource;
using dsp::SeedDecision;
using dsp::test::Buffer;
using dsp::test::FakeProgramBytes;

/// The decision when U3 is not used because of this defect.
// uses-cert: stamp GOLD 8E85-729E-7CF6-BBA6
SeedDecision decisionFor(ProgramFileDefect defect)
{
    return dsp::ProgramSeeder::decide({ProgramSource::Internal, defect});
}

/// The seeder of a fake internal copy.
// uses-cert: stamp GOLD F79B-8789-3F21-C1EB
struct Seeder : ::testing::Test {
    FakeProgramBytes internal{dsp::test::committedImage()};
    dsp::ProgramSeeder seeder{internal, dsp::kFirmwareProgramIdentity};
    Buffer buffer = Buffer(dsp::kProgramFileMaxBytes.value());
};

// uses-cert: stamp GOLD BC74-BC5A-6C18-EED2
TEST(SeedDecision, WritesWhenTheFileIsMissingOrBad)
{
    using enum ProgramFileDefect;
    for (const auto defect : {Absent, OtherProgram, BadCrc, BadHeader,
             BadLength, BadImage}) {
        EXPECT_EQ(decisionFor(defect), SeedDecision::Write)
            << dsp::healthText(defect);
    }
}

// uses-cert: stamp GOLD 11EA-50C1-0A30-528B
TEST(SeedDecision, KeepsWhenU3CannotBeRead)
{
    EXPECT_EQ(decisionFor(ProgramFileDefect::VolumeNotReady),
              SeedDecision::Keep);
    EXPECT_EQ(decisionFor(ProgramFileDefect::ReadError), SeedDecision::Keep);
}

// uses-cert: stamp GOLD 66D7-5486-C469-1C38
TEST(SeedDecision, KeepsAGoodFile)
{
    EXPECT_EQ(dsp::ProgramSeeder::decide({ProgramSource::U3, std::nullopt}),
              SeedDecision::Keep);
}

// uses-cert: stamp GOLD A2C4-8AD4-31A2-6621
TEST_F(Seeder, PreparesAFileThatReadsBack)
{
    const auto file = seeder.prepare(buffer);
    ASSERT_TRUE(file);
    EXPECT_EQ(file->data(), buffer.data());
    const auto image =
        dsp::parseProgramFile(*file, dsp::kFirmwareProgramIdentity);
    ASSERT_TRUE(image);
    EXPECT_TRUE(std::ranges::equal(*image, internal.held));
}

// uses-cert: stamp GOLD 30D5-C7C2-1839-FBD0
TEST_F(Seeder, PreparesNothingInABufferTooSmall)
{
    Buffer small(internal.held.size());
    EXPECT_EQ(seeder.prepare(small).error(), ProgramFileDefect::BadLength);
}

// uses-cert: stamp GOLD 4A6A-51C3-03AF-6EAD
TEST_F(Seeder, PreparesNothingFromABadInternalImage)
{
    internal.held.front() ^= dsp::test::kFlippedBit;
    EXPECT_EQ(seeder.prepare(buffer).error(), ProgramFileDefect::BadImage);
}

// uses-cert: stamp GOLD AE7E-B5F7-CAB8-B213
TEST_F(Seeder, PreparesNothingWhenTheInternalCopyCannotBeRead)
{
    internal.defect = ProgramFileDefect::ReadError;
    EXPECT_EQ(seeder.prepare(buffer).error(), ProgramFileDefect::ReadError);
}

}  // namespace
