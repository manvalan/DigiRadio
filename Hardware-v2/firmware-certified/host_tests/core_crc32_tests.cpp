// uses-cert: stamp-file GOLD 484B-F162-0188-4D28
/// @file
/// Host tests of the CRC-32 of the core component: IEEE reference vectors.

#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "core/crc32.hpp"
#include "core_test_constants.hpp"

// uses-cert: stamp GOLD A49F-A662-01D7-00A9
TEST(CoreCrc32, StandardCheckValueOfNineDigitsMatches)
{
    const std::vector<std::uint8_t> bytes(
        core_test::kCrcCheckInput.begin(), core_test::kCrcCheckInput.end());
    EXPECT_EQ(core::crc32(bytes), core_test::kCrcCheckValue);
}

// uses-cert: stamp GOLD D4D6-DAF3-6040-10DD
TEST(CoreCrc32, EmptyInputGivesZero)
{
    EXPECT_EQ(core::crc32(std::vector<std::uint8_t>{}), 0U);
}

// uses-cert: stamp GOLD 239D-003D-3E3A-9426
TEST(CoreCrc32, SingleByteVectorMatches)
{
    const std::vector<std::uint8_t> bytes{core_test::kCrcSingleByte};
    EXPECT_EQ(core::crc32(bytes), core_test::kCrcSingleByteValue);
}
