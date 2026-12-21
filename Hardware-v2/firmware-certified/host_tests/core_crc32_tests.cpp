// uses-cert: stamp-file GOLD 34CA-245F-DF47-694B
/// @file
/// Host tests of the CRC-32 of the core component: IEEE reference vectors.

#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "core/crc32.hpp"
#include "core_test_constants.hpp"

// uses-cert: stamp GOLD 439F-C051-44FE-CD70
TEST(CoreCrc32, StandardCheckValueOfNineDigitsMatches)
{
    const std::vector<std::uint8_t> bytes(
        core_test::kCrcCheckInput.begin(), core_test::kCrcCheckInput.end());
    EXPECT_EQ(core::crc32(bytes), core_test::kCrcCheckValue);
}

// uses-cert: stamp GOLD 1CFC-48D1-645B-FB88
TEST(CoreCrc32, EmptyInputGivesZero)
{
    EXPECT_EQ(core::crc32(std::vector<std::uint8_t>{}), 0U);
}

// uses-cert: stamp GOLD B6FA-6195-2E00-91B8
TEST(CoreCrc32, SingleByteVectorMatches)
{
    const std::vector<std::uint8_t> bytes{core_test::kCrcSingleByte};
    EXPECT_EQ(core::crc32(bytes), core_test::kCrcSingleByteValue);
}
