// uses-cert: stamp-file GOLD 4B2C-F097-7A3A-4180
/// @file
/// Host tests of the store reader: addresses, bounds and flash failure.

#include <array>
#include <cstdint>
#include <expected>
#include <gtest/gtest.h>
#include <limits>
#include <vector>

#include "fake_flash_chip_api.hpp"
#include "core/flash_map.hpp"
#include "../radio_core/store_test_values.hpp"
#include "radio_shell/store_flash_reader.hpp"
#include "radio_shell_test_constants.hpp"

using namespace radio_shell_test;
using radio_test::storeAt;

namespace {

/// Where the store starts in the chip, and how long it is.
constexpr auto kStoreStart = static_cast<std::uint64_t>(
    core::kImageStoreRegion.start().fromOrigin().value());
constexpr auto kStoreLength = static_cast<std::uint64_t>(
    core::kImageStoreRegion.length().value());

}  // namespace

/// An offset counts from the start of the store.
// uses-cert: stamp GOLD E593-5787-928B-1EDE
TEST(StoreFlashReaderTest, ReadsFromTheStoreStart)
{
    FakeFlashChipApi chip;
    const radio_shell::StoreFlashReader reader(chip);
    std::array<std::uint8_t, kSampleSize> out{};
    EXPECT_EQ(reader.read(storeAt(kSampleOffset), out), kSampleSize);
    ASSERT_EQ(chip.reads().size(), 1U);
    EXPECT_EQ(chip.reads().front().address,
              kStoreStart + kSampleOffset);
    EXPECT_EQ(chip.reads().front().size, kSampleSize);
    EXPECT_EQ(out.back(), 1U);
}

namespace {

/// One refused read: its error, and the chip untouched.
// uses-cert: stamp GOLD 45EF-3D32-CA45-32D6
void expectRefused(std::size_t offset, std::size_t size)
{
    FakeFlashChipApi chip;
    const radio_shell::StoreFlashReader reader(chip);
    std::vector<std::uint8_t> out(size);
    EXPECT_EQ(reader.read(storeAt(offset), out),
              std::unexpected(radio::RadioError::BadArgument));
    EXPECT_TRUE(chip.reads().empty());
}

}  // namespace

/// No byte outside the store is ever read.
// uses-cert: stamp GOLD 5177-8961-C910-EF0D
TEST(StoreFlashReaderTest, RefusesAReadThatCrossesTheStoreEnd)
{
    expectRefused(kStoreLength - kSampleSize + 1, kSampleSize);
    expectRefused(kStoreLength, 1);
    expectRefused(kStoreLength + 1, 0);
}

/// An offset near the integer limit cannot wrap back into the store.
// uses-cert: stamp GOLD 87F7-1F44-6098-275A
TEST(StoreFlashReaderTest, RefusesAnOffsetThatWouldWrap)
{
    expectRefused(std::numeric_limits<std::size_t>::max(), kSampleSize);
}

/// The last bytes of the store can be read.
// uses-cert: stamp GOLD B656-0819-AF81-C666
TEST(StoreFlashReaderTest, ReadsUpToTheStoreEnd)
{
    FakeFlashChipApi chip;
    const radio_shell::StoreFlashReader reader(chip);
    std::array<std::uint8_t, kSampleSize> out{};
    EXPECT_EQ(reader.read(storeAt(kStoreLength - kSampleSize), out),
              kSampleSize);
    EXPECT_EQ(chip.reads().size(), 1U);
}

/// A chip that fails the read is a bus error, not a read of bytes.
// uses-cert: stamp GOLD 4C35-BF56-54C8-8D5C
TEST(StoreFlashReaderTest, ReportsAFailedReadAsBusError)
{
    FakeFlashChipApi chip;
    chip.failWith(boot_shell::kEspFail);
    const radio_shell::StoreFlashReader reader(chip);
    std::array<std::uint8_t, kSampleSize> out{};
    EXPECT_EQ(reader.read(storeAt(0), out),
              std::unexpected(radio::RadioError::Bus));
}
