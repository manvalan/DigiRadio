// uses-cert: stamp-file GOLD 5141-1A3E-1A89-63C8
/// @file
/// Host tests of the CRC-32 of the image store.

#include <span>

#include <gtest/gtest.h>

#include "image_test_constants.hpp"
#include "radio/image_crc32.hpp"

/// The standard check value of CRC-32 (zlib, IEEE).
// uses-cert: stamp GOLD 4423-6323-235C-5C2B
TEST(ImageCrc32, MatchesTheStandardCheckValue)
{
    radio::Crc32 crc;
    crc.update(radio_test::kCheckInput);
    EXPECT_EQ(crc.value(), radio_test::kCheckCrc);
}

/// Feeding the bytes in pieces gives the same value as all at once.
// uses-cert: stamp GOLD 6E23-BB49-F834-5263
TEST(ImageCrc32, PiecesGiveTheSameValue)
{
    const std::span bytes(radio_test::kCheckInput);
    radio::Crc32 crc;
    crc.update(bytes.first(radio_test::kCheckSplit));
    crc.update(bytes.subspan(radio_test::kCheckSplit));
    EXPECT_EQ(crc.value(), radio_test::kCheckCrc);
}
