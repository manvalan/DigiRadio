// uses-cert: stamp-file GOLD E2E3-0D11-1DB1-9306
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
// uses-cert: stamp GOLD 7B31-96CC-047D-25F9
struct Reader {
    dsp::test::FakeU14Link link;
    dsp::Eeprom25aa1024 eeprom{link};
    dsp::U14ReadJob job{eeprom};
    Buffer bytes = dsp::test::committedSelfBoot();
    dsp::SelfBootImage image{*dsp::SelfBootImage::parse(bytes)};

    /// Steps the job until it ends; the error, if it ended in one.
    // uses-cert: stamp GOLD 6C51-7D62-F32C-E338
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
// uses-cert: stamp GOLD EFA3-D40E-B9C8-63BA
TEST(U14Read, TheImageInTheChipIsSame)
{
    Reader reader;
    reader.link.store(reader.bytes);
    EXPECT_EQ(reader.verdict(), U14State::Same);
    EXPECT_EQ(reader.job.done().value(), dsp::kU14WholePercent);
}

/// One byte is enough, wherever it is, the last one included.
// uses-cert: stamp GOLD 319E-133E-5585-6A99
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

/// An erased chip (all 0xFF) is Blank, never Same.
// uses-cert: stamp GOLD 3983-8C17-E8DB-6C9B
TEST(U14Read, AnErasedChipIsBlank)
{
    Reader reader;
    EXPECT_EQ(reader.verdict(), U14State::Blank);
}

/// All 0x00 is a bus that answers nothing: Unreadable, never writable.
// uses-cert: stamp GOLD 9845-50C4-91CD-74D4
TEST(U14Read, AllZeroIsUnreadable)
{
    Reader reader;
    std::ranges::fill(reader.link.content, 0);
    EXPECT_EQ(reader.verdict(), U14State::Unreadable);
}

/// Another signature ends the read at once, without reading a byte.
// uses-cert: stamp GOLD A2F1-3E80-F618-960D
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
// uses-cert: stamp GOLD 450C-B878-0216-BC39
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
// uses-cert: stamp GOLD 77B2-E5E5-71CE-0516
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
