// uses-cert: stamp-file GOLD 474D-9D0D-B50E-CBB7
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
// uses-cert: stamp GOLD 1CF4-8873-D917-E4BF
std::vector<std::uint8_t> bytesOf(std::string_view text)
{
    return std::vector<std::uint8_t>(text.begin(), text.end());
}

}  // namespace

// uses-cert: stamp GOLD 7F62-E617-4D88-394A
TEST(Crc32, StandardCheckValueOfNineDigitsMatches)
{
    EXPECT_EQ(ble_maint::crc32(bytesOf(ble_maint_test::kCrcCheckInput)),
              ble_maint_test::kCrcCheckValue);
}

// uses-cert: stamp GOLD 8B37-04AD-1EAE-8943
TEST(Crc32, EmptyInputGivesZero)
{
    EXPECT_EQ(ble_maint::crc32(std::vector<std::uint8_t>{}), 0U);
}

// uses-cert: stamp GOLD DFFA-36FA-43BA-B868
TEST(Crc32, OneChangedByteChangesTheChecksum)
{
    const std::vector<std::uint8_t> original =
        bytesOf(ble_maint_test::kCrcCheckInput);
    std::vector<std::uint8_t> changed = original;
    changed.back() ^= ble_maint_test::kFlipMask;
    EXPECT_NE(ble_maint::crc32(original), ble_maint::crc32(changed));
}
