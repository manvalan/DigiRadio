// uses-cert: stamp-file GOLD 2E44-9AE3-4129-1176
/// @file
/// Host tests of the CRC-32 that protects the stored SRP verifier record.

#include <cstdint>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "ble_maint/crc32.hpp"
#include "srp_record_test_constants.hpp"

namespace {

/// The bytes of a text, as the checksum reads them.
// uses-cert: stamp GOLD E235-9439-ED07-70C7
std::vector<std::uint8_t> bytesOf(std::string_view text)
{
    return std::vector<std::uint8_t>(text.begin(), text.end());
}

}  // namespace

// uses-cert: stamp GOLD 2A74-CCB2-CF42-054E
TEST(Crc32, StandardCheckValueOfNineDigitsMatches)
{
    EXPECT_EQ(ble_maint::crc32(bytesOf(ble_maint_test::kCrcCheckInput)),
              ble_maint_test::kCrcCheckValue);
}

// uses-cert: stamp GOLD 226A-95B3-0A8D-A5DA
TEST(Crc32, EmptyInputGivesZero)
{
    EXPECT_EQ(ble_maint::crc32(std::vector<std::uint8_t>{}), 0U);
}

// uses-cert: stamp GOLD 8708-6FBD-1777-787E
TEST(Crc32, OneChangedByteChangesTheChecksum)
{
    const std::vector<std::uint8_t> original =
        bytesOf(ble_maint_test::kCrcCheckInput);
    std::vector<std::uint8_t> changed = original;
    changed.back() ^= ble_maint_test::kFlipMask;
    EXPECT_NE(ble_maint::crc32(original), ble_maint::crc32(changed));
}
