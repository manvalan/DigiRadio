// uses-cert: stamp-file GOLD 707F-BFE9-91C0-36B7
/// @file
/// Host tests of the stepped read of U14 and of its verdict.

#include <gtest/gtest.h>

#include <algorithm>

#include "dsp/u14_read_job.hpp"
#include "u14_fakes.hpp"
#include "u14_test_constants.hpp"
#include "u14_test_data.hpp"

namespace {

using dsp::test::Buffer;
using dsp::U14State;

/// A chip, the job on it and the image it is compared with.
// uses-cert: stamp GOLD E97B-226F-3CB3-189F
struct Reader {
    dsp::test::FakeU14Link link;
    dsp::Eeprom25aa1024 eeprom{link};
    dsp::U14ReadJob job{eeprom};
    Buffer bytes = dsp::test::committedSelfBoot();
    dsp::SelfBootImage image{*dsp::SelfBootImage::parse(bytes)};

    /// Steps the job until it ends; the error, if it ended in one.
    // uses-cert: stamp GOLD 259F-EDA4-43DC-89EF
    std::expected<U14State, dsp::U14Error> verdict()
    {
        job.start(image.size());
        auto progress = job.step();
        while (progress && *progress == dsp::U14Progress::More) {
            progress = job.step();
        }
        if (!progress) {
            return std::unexpected(progress.error());
        }
        return dsp::classifyU14(job.sample(), image);
    }
};

}  // namespace

/// Every byte equal is Same, and only then.
// uses-cert: stamp GOLD 19EC-3900-26A6-9CF0
TEST(U14Read, TheImageInTheChipIsSame)
{
    Reader reader;
    reader.link.store(reader.bytes);
    EXPECT_EQ(reader.verdict(), U14State::Same);
    EXPECT_EQ(reader.job.done().value(), dsp::kU14WholePercent);
}

/// One byte is enough, wherever it is, the last one included.
// uses-cert: stamp GOLD A011-4761-031C-6111
TEST(U14Read, OneByteMakesItDifferent)
{
    Reader reader;
    for (const std::size_t at : {std::size_t{0}, dsp::test::kImageMiddleByte,
             dsp::kSelfBootImageBytes - 1}) {
        reader.link.store(reader.bytes);
        reader.link.content[at] ^= 1;
        EXPECT_EQ(reader.verdict(), U14State::Different) << at;
    }
}

/// An erased or all-zero chip is Blank, never Same.
// uses-cert: stamp GOLD 1AF3-3ED1-1533-23E2
TEST(U14Read, AnEmptyChipIsBlank)
{
    Reader reader;
    EXPECT_EQ(reader.verdict(), U14State::Blank);
    std::ranges::fill(reader.link.content, 0);
    EXPECT_EQ(reader.verdict(), U14State::Blank);
}

/// Another signature ends the read at once, without reading a byte.
// uses-cert: stamp GOLD 2028-42CE-0E08-97A3
TEST(U14Read, AnotherChipIsUnreadable)
{
    Reader reader;
    for (const std::uint8_t silent : {dsp::test::kSilentLineLow,
             dsp::test::kSilentLineHigh}) {
        reader.link.signature = silent;
        reader.link.commands.clear();
        EXPECT_EQ(reader.verdict(), U14State::Unreadable);
        EXPECT_EQ(reader.link.commands.size(), 1U);
    }
}

/// The chunks follow each other up to the last byte of the image.
// uses-cert: stamp GOLD 2306-4CCC-5C4D-8798
TEST(U14Read, ReadsInChunks)
{
    Reader reader;
    ASSERT_TRUE(reader.verdict());
    const std::size_t chunks =
        dsp::kSelfBootImageBytes / dsp::kU14ReadChunkBytes;
    ASSERT_EQ(reader.link.commands.size(),
        chunks + dsp::test::kProbeTransactions);
    EXPECT_EQ(reader.link.commands[2], dsp::test::kFirstReadCommand);
}

/// A bus error, a floating status or a chip gone before the end is an error.
// uses-cert: stamp GOLD 5919-0780-2735-478E
TEST(U14Read, AFailureIsAnError)
{
    Reader reader;
    reader.link.failAt = dsp::test::kFailedTransaction;
    EXPECT_EQ(reader.verdict().error(), dsp::U14Error::Bus);
    reader.link.failAt = 0;
    reader.link.status = dsp::test::kSilentLineHigh;
    EXPECT_EQ(reader.verdict().error(), dsp::U14Error::BadStatus);
    reader.link.status = 0;
    reader.job.start(reader.image.size());
    ASSERT_TRUE(reader.job.step());
    reader.link.signature = dsp::test::kSilentLineLow;
    auto progress = reader.job.step();
    while (progress && *progress == dsp::U14Progress::More) {
        progress = reader.job.step();
    }
    EXPECT_EQ(progress.error(), dsp::U14Error::WrongSignature);
}
