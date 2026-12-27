// uses-cert: stamp-file GOLD 3DA3-B70D-8D7D-6AFC
/// @file
/// Host tests of the sample that says whether U3 is blank.

#include <algorithm>

#include <gtest/gtest.h>

#include "fake_erased_reader.hpp"
#include "fs_blank_test_constants.hpp"
#include "storage/fs_blank.hpp"

namespace {

using platform::PlatformError;
using storage::FsContent;
using storage_test::FakeErasedReader;

/// What the sample says of a part with one written byte.
// uses-cert: stamp GOLD 3256-B1F7-ABFB-2ADD
FsContent contentWith(std::uint32_t at)
{
    FakeErasedReader reader;
    reader.written = {at};
    return storage::sampledContent(reader).value();
}

// uses-cert: stamp GOLD BDD0-CDA3-09B9-28F5
TEST(FsBlank, AnErasedPartIsBlankOnTheWholeSample)
{
    FakeErasedReader reader;
    EXPECT_EQ(storage::sampledContent(reader), FsContent::Blank);
    EXPECT_EQ(reader.offsets.size(), storage_test::kBlankReads);
    EXPECT_EQ(std::ranges::max(reader.offsets), storage_test::kLastSample);
}

/// A byte in a superblock is a volume, or what is left of one: Written,
/// whatever the rest holds.
// uses-cert: stamp GOLD E775-492B-6DEF-B459
TEST(FsBlank, AByteInASuperblockIsContent)
{
    for (const std::uint32_t at :
         {std::uint32_t{0}, storage_test::kSecondBlock,
          storage_test::kLastSuperblockByte}) {
        EXPECT_EQ(contentWith(at), FsContent::Written) << at;
    }
}

/// Erased superblocks before written sectors are what a format that went
/// forward and was cut leaves: an interrupted format, not a volume.
// uses-cert: stamp GOLD 1166-E0E8-D08D-580C
TEST(FsBlank, ErasedSuperblocksBeforeContentAreAnInterruptedFormat)
{
    for (const std::uint32_t at :
         {storage_test::kSecondSample, storage_test::kLastSampledByte}) {
        EXPECT_EQ(contentWith(at), FsContent::PrefixErased) << at;
    }
}

/// A valid volume always has its superblock written, so it is never read as
/// an interrupted format, even when the rest of the part is erased.
// uses-cert: stamp GOLD D327-BE02-8F48-5E2D
TEST(FsBlank, AValidVolumeIsNeverPrefixErased)
{
    FakeErasedReader reader;
    reader.written = {std::uint32_t{0}, storage_test::kSecondBlock,
                      storage_test::kSecondSample};
    EXPECT_EQ(storage::sampledContent(reader), FsContent::Written);
}

// uses-cert: stamp GOLD 01CB-D668-8EB4-03BC
TEST(FsBlank, AFailedReadIsNotBlank)
{
    FakeErasedReader reader;
    reader.result = std::unexpected{PlatformError::Timeout};
    EXPECT_EQ(storage::sampledContent(reader).error(),
              PlatformError::Timeout);
}

// uses-cert: stamp GOLD 8F3A-D87A-B4B3-8D32
TEST(FsBlank, AShortReadIsNotBlank)
{
    FakeErasedReader reader;
    reader.missing = 1;
    EXPECT_EQ(storage::sampledContent(reader).error(), PlatformError::Driver);
}

}  // namespace
