// uses-cert: stamp-file GOLD 01E1-D8B6-B6E9-56A5
/// @file
/// Host tests of the CRC-32 of the image store.

#include <span>

#include <gtest/gtest.h>

#include "store_test_values.hpp"
#include "core/crc32.hpp"
#include "image_test_constants.hpp"
#include "radio/image_crc32.hpp"

/// The standard check value of CRC-32 (zlib, IEEE).
// uses-cert: stamp GOLD 06B9-DD5B-5BB5-9BA0
TEST(ImageCrc32, MatchesTheStandardCheckValue)
{
    radio::Crc32Accumulator crc;
    crc.update(radio_test::kCheckInput);
    EXPECT_EQ(crc.value(), radio_test::crcOf(radio_test::kCheckCrc));
}

/// Feeding the bytes in pieces gives the same value as all at once.
// uses-cert: stamp GOLD 5455-55F2-732F-D4CA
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
// uses-cert: stamp GOLD C886-004F-6EAC-7DA5
TEST(ImageCrc32, IsTheCrcOfTheCore)
{
    EXPECT_EQ(core::crc32(radio_test::kCheckInput), radio_test::kCheckCrc);
    radio::Crc32Accumulator crc;
    crc.update(radio_test::kCheckInput);
    EXPECT_EQ(crc.value().value(), core::crc32(radio_test::kCheckInput));
}
