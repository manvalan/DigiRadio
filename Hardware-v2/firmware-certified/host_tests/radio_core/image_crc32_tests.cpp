// uses-cert: stamp-file GOLD 9CB0-A852-7280-16D2
/// @file
/// Host tests of the CRC-32 of the image store.

#include <span>

#include <gtest/gtest.h>

#include "store_test_values.hpp"
#include "core/crc32.hpp"
#include "image_test_constants.hpp"
#include "radio/image_crc32.hpp"

/// The standard check value of CRC-32 (zlib, IEEE).
// uses-cert: stamp GOLD E40B-B7D3-8E94-1D59
TEST(ImageCrc32, MatchesTheStandardCheckValue)
{
    radio::Crc32Accumulator crc;
    crc.update(radio_test::kCheckInput);
    EXPECT_EQ(crc.value(), radio_test::crcOf(radio_test::kCheckCrc));
}

/// Feeding the bytes in pieces gives the same value as all at once.
// uses-cert: stamp GOLD D689-2378-0F45-562F
TEST(ImageCrc32, PiecesGiveTheSameValue)
{
    const std::span bytes(radio_test::kCheckInput);
    radio::Crc32Accumulator crc;
    crc.update(bytes.first(radio_test::kCheckSplit));
    crc.update(bytes.subspan(radio_test::kCheckSplit));
    EXPECT_EQ(crc.value(), radio_test::crcOf(radio_test::kCheckCrc));
}

/// The one-shot CRC of the core is the same CRC as the accumulator, so
/// that either can check what the other wrote.
// uses-cert: stamp GOLD 818E-215D-D3BE-D47A
TEST(ImageCrc32, IsTheCrcOfTheCore)
{
    EXPECT_EQ(core::crc32(radio_test::kCheckInput), radio_test::kCheckCrc);
    radio::Crc32Accumulator crc;
    crc.update(radio_test::kCheckInput);
    EXPECT_EQ(crc.value().value(), core::crc32(radio_test::kCheckInput));
}
