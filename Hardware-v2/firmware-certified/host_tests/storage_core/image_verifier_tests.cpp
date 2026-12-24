// uses-cert: stamp-file GOLD 7431-B06B-C8A5-3684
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
// uses-cert: stamp GOLD 573D-D4AA-2269-C2B2
std::uint32_t crcOf(std::span<const std::uint8_t> data)
{
    storage::Crc32 crc;
    crc.update(data);
    return crc.value();
}

/// Data of the given size with a pattern that does not repeat per chunk.
// uses-cert: stamp GOLD 9B64-5249-8E4F-0C96
Bytes image(std::size_t size)
{
    Bytes data(size);
    for (std::size_t i = 0; i < size; ++i) {
        data[i] = static_cast<std::uint8_t>(i * storage_test::kPatternStep);
    }
    return data;
}

/// What a flash that holds exactly these bytes must satisfy.
// uses-cert: stamp GOLD 1183-B808-F8C2-A12C
ImageExpectation expectationOf(const Bytes& data)
{
    return {static_cast<std::uint32_t>(data.size()), crcOf(data)};
}

// uses-cert: stamp GOLD 416C-CFEF-8D58-AAF9
TEST(Crc32, ChecksTheReferenceInput)
{
    EXPECT_EQ(crcOf(storage_test::kCrcCheckInput),
              storage_test::kCrcCheckValue);
}

// uses-cert: stamp GOLD C8B6-508B-AD23-8402
TEST(Crc32, IsZeroForNoData)
{
    EXPECT_EQ(storage::Crc32{}.value(), 0U);
    EXPECT_EQ(crcOf({}), 0U);
}

// uses-cert: stamp GOLD 543F-9A99-54E9-10FF
TEST(Crc32, GivesTheSameValueInTwoChunks)
{
    const std::span input{storage_test::kCrcCheckInput};
    storage::Crc32 crc;
    crc.update(input.first(storage_test::kCrcSplit));
    crc.update(input.subspan(storage_test::kCrcSplit));
    EXPECT_EQ(crc.value(), storage_test::kCrcCheckValue);
}

// uses-cert: stamp GOLD DF5D-450A-5DAB-93E8
TEST(VerifyImage, MatchesAnEqualImageOfUnevenSize)
{
    const Bytes data = image(storage_test::kImageBytes);
    FakeBlockReader reader{data};
    EXPECT_EQ(storage::verifyImage(reader, expectationOf(data)),
              ImageVerdict::Match);
}

// uses-cert: stamp GOLD 6D81-DE33-370C-E68F
TEST(VerifyImage, MatchesAnImageOfWholeChunks)
{
    const Bytes data = image(storage_test::kWholeChunksBytes);
    FakeBlockReader reader{data};
    EXPECT_EQ(storage::verifyImage(reader, expectationOf(data)),
              ImageVerdict::Match);
}

// uses-cert: stamp GOLD ACF6-2A7B-20D6-9FF6
TEST(VerifyImage, FindsOneChangedByte)
{
    Bytes data = image(storage_test::kImageBytes);
    const ImageExpectation expected = expectationOf(data);
    data[storage_test::kMiddleOffset] ^= 1U;
    FakeBlockReader reader{data};
    EXPECT_EQ(storage::verifyImage(reader, expected), ImageVerdict::Mismatch);
}

// uses-cert: stamp GOLD 7BE0-E029-ADB6-DDA8
TEST(VerifyImage, FindsAChangedLastByte)
{
    Bytes data = image(storage_test::kImageBytes);
    const ImageExpectation expected = expectationOf(data);
    data.back() ^= 1U;
    FakeBlockReader reader{data};
    EXPECT_EQ(storage::verifyImage(reader, expected), ImageVerdict::Mismatch);
}

// uses-cert: stamp GOLD 2BB2-5208-AF25-D2EA
TEST(VerifyImage, ReportsAReadFailureInTheMiddle)
{
    const Bytes data = image(storage_test::kImageBytes);
    FakeBlockReader reader{data};
    reader.failAt(storage_test::kMiddleOffset);
    EXPECT_EQ(storage::verifyImage(reader, expectationOf(data)),
              ImageVerdict::ReadError);
}

// uses-cert: stamp GOLD A415-70F9-3752-C397
TEST(VerifyImage, ReportsAShortRead)
{
    const Bytes data = image(storage_test::kImageBytes);
    FakeBlockReader reader{data};
    reader.cutAt(storage_test::kMiddleOffset);
    EXPECT_EQ(storage::verifyImage(reader, expectationOf(data)),
              ImageVerdict::ReadError);
}

// uses-cert: stamp GOLD 900C-43D8-A97A-5019
TEST(VerifyImage, MatchesAnEmptyImage)
{
    FakeBlockReader reader{Bytes{}};
    EXPECT_EQ(storage::verifyImage(reader, {0, 0}), ImageVerdict::Match);
}

// uses-cert: stamp GOLD DF22-AEE3-12BB-CE45
TEST(VerifyImage, FindsAWrongCrcForAnEmptyImage)
{
    FakeBlockReader reader{Bytes{}};
    EXPECT_EQ(storage::verifyImage(reader, {0, 1}), ImageVerdict::Mismatch);
}

}  // namespace
