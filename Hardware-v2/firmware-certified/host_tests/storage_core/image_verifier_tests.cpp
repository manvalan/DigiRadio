// uses-cert: stamp-file GOLD C85A-F82F-E8EC-A5BB
/// @file
/// Host tests of the CRC-32 and of the image verifier.

#include <gtest/gtest.h>

#include <vector>

#include "fake_block_reader.hpp"
#include "image_verifier_test_constants.hpp"
#include "storage/crc32.hpp"
#include "storage/image_verifier.hpp"

namespace {

using storage::ImageExpectation;
using storage::ImageVerdict;
using storage_test::FakeBlockReader;
using Bytes = std::vector<std::uint8_t>;

/// CRC of the bytes in one update.
// uses-cert: stamp GOLD 8079-76FC-4DA7-43AF
std::uint32_t crcOf(std::span<const std::uint8_t> data)
{
    storage::Crc32 crc;
    crc.update(data);
    return crc.value();
}

/// Data of the given size with a pattern that does not repeat per chunk.
// uses-cert: stamp GOLD 733F-1120-1D59-F71D
Bytes image(std::size_t size)
{
    Bytes data(size);
    for (std::size_t i = 0; i < size; ++i) {
        data[i] = static_cast<std::uint8_t>(i * storage_test::kPatternStep);
    }
    return data;
}

/// What a flash that holds exactly these bytes must satisfy.
// uses-cert: stamp GOLD 4D49-7EA1-297A-B009
ImageExpectation expectationOf(const Bytes& data)
{
    return {static_cast<std::uint32_t>(data.size()), crcOf(data)};
}

// uses-cert: stamp GOLD EE62-492A-AB41-2D2E
TEST(Crc32, ChecksTheReferenceInput)
{
    EXPECT_EQ(crcOf(storage_test::kCrcCheckInput),
              storage_test::kCrcCheckValue);
}

// uses-cert: stamp GOLD 4FD4-91D8-68B3-3D85
TEST(Crc32, IsZeroForNoData)
{
    EXPECT_EQ(storage::Crc32{}.value(), 0U);
    EXPECT_EQ(crcOf({}), 0U);
}

// uses-cert: stamp GOLD 06E1-DDD6-CB5F-65DD
TEST(Crc32, GivesTheSameValueInTwoChunks)
{
    const std::span input{storage_test::kCrcCheckInput};
    storage::Crc32 crc;
    crc.update(input.first(storage_test::kCrcSplit));
    crc.update(input.subspan(storage_test::kCrcSplit));
    EXPECT_EQ(crc.value(), storage_test::kCrcCheckValue);
}

// uses-cert: stamp GOLD 9243-B4D4-8B9D-0702
TEST(VerifyImage, MatchesAnEqualImageOfUnevenSize)
{
    const Bytes data = image(storage_test::kImageBytes);
    FakeBlockReader reader{data};
    EXPECT_EQ(storage::verifyImage(reader, expectationOf(data)),
              ImageVerdict::Match);
}

// uses-cert: stamp GOLD A14F-D9FF-183D-0CC5
TEST(VerifyImage, MatchesAnImageOfWholeChunks)
{
    const Bytes data = image(storage_test::kWholeChunksBytes);
    FakeBlockReader reader{data};
    EXPECT_EQ(storage::verifyImage(reader, expectationOf(data)),
              ImageVerdict::Match);
}

// uses-cert: stamp GOLD 148E-5EA5-2399-1A34
TEST(VerifyImage, FindsOneChangedByte)
{
    Bytes data = image(storage_test::kImageBytes);
    const ImageExpectation expected = expectationOf(data);
    data[storage_test::kMiddleOffset] ^= 1U;
    FakeBlockReader reader{data};
    EXPECT_EQ(storage::verifyImage(reader, expected), ImageVerdict::Mismatch);
}

// uses-cert: stamp GOLD 8C04-BCD4-C085-BE6A
TEST(VerifyImage, FindsAChangedLastByte)
{
    Bytes data = image(storage_test::kImageBytes);
    const ImageExpectation expected = expectationOf(data);
    data.back() ^= 1U;
    FakeBlockReader reader{data};
    EXPECT_EQ(storage::verifyImage(reader, expected), ImageVerdict::Mismatch);
}

// uses-cert: stamp GOLD 5E95-85BE-4008-4ACA
TEST(VerifyImage, ReportsAReadFailureInTheMiddle)
{
    const Bytes data = image(storage_test::kImageBytes);
    FakeBlockReader reader{data};
    reader.failAt(storage_test::kMiddleOffset);
    EXPECT_EQ(storage::verifyImage(reader, expectationOf(data)),
              ImageVerdict::ReadError);
}

// uses-cert: stamp GOLD 07BF-5847-BEB5-60D0
TEST(VerifyImage, ReportsAShortRead)
{
    const Bytes data = image(storage_test::kImageBytes);
    FakeBlockReader reader{data};
    reader.cutAt(storage_test::kMiddleOffset);
    EXPECT_EQ(storage::verifyImage(reader, expectationOf(data)),
              ImageVerdict::ReadError);
}

// uses-cert: stamp GOLD 8274-CB94-C266-E296
TEST(VerifyImage, MatchesAnEmptyImage)
{
    FakeBlockReader reader{Bytes{}};
    EXPECT_EQ(storage::verifyImage(reader, {0, 0}), ImageVerdict::Match);
}

// uses-cert: stamp GOLD 7B07-EE8D-A14A-052E
TEST(VerifyImage, FindsAWrongCrcForAnEmptyImage)
{
    FakeBlockReader reader{Bytes{}};
    EXPECT_EQ(storage::verifyImage(reader, {0, 1}), ImageVerdict::Mismatch);
}

}  // namespace
