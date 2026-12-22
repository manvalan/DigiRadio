// uses-cert: stamp-file GOLD 64E9-6FEF-7B5D-D71B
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
// uses-cert: stamp GOLD FA71-438C-8241-E7FE
FsContent contentWith(std::uint32_t at)
{
    FakeErasedReader reader;
    reader.written = {at};
    return storage::sampledContent(reader).value();
}

// uses-cert: stamp GOLD 18B9-E073-9DA4-8B9F
TEST(FsBlank, AnErasedPartIsBlankOnTheWholeSample)
{
    FakeErasedReader reader;
    EXPECT_EQ(storage::sampledContent(reader), FsContent::Blank);
    EXPECT_EQ(reader.offsets.size(), storage_test::kBlankReads);
    EXPECT_EQ(std::ranges::max(reader.offsets), storage_test::kLastSample);
}

// uses-cert: stamp GOLD F26F-2CCC-F22E-24AE
TEST(FsBlank, AByteInAnySampledZoneIsContent)
{
    for (const std::uint32_t at :
         {std::uint32_t{0}, storage_test::kSecondBlock,
          storage_test::kSecondSample, storage_test::kLastSampledByte}) {
        EXPECT_EQ(contentWith(at), FsContent::Written) << at;
    }
}

// uses-cert: stamp GOLD 45D3-BCA9-86A8-DB6E
TEST(FsBlank, AFailedReadIsNotBlank)
{
    FakeErasedReader reader;
    reader.result = std::unexpected{PlatformError::Timeout};
    EXPECT_EQ(storage::sampledContent(reader).error(),
              PlatformError::Timeout);
}

// uses-cert: stamp GOLD 605B-097E-BF71-CA48
TEST(FsBlank, AShortReadIsNotBlank)
{
    FakeErasedReader reader;
    reader.missing = 1;
    EXPECT_EQ(storage::sampledContent(reader).error(), PlatformError::Driver);
}

}  // namespace
