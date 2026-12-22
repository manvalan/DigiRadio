// uses-cert: stamp-file GOLD 5BF3-BAA8-9095-BFB2
/// @file
/// Host tests of the store reader: addresses, bounds and flash failure.

#include <array>
#include <cstdint>
#include <expected>
#include <gtest/gtest.h>
#include <limits>
#include <vector>

#include "fake_flash_chip_api.hpp"
#include "radio/image_store_constants.hpp"
#include "radio_shell/store_flash_reader.hpp"
#include "radio_shell_test_constants.hpp"

using namespace radio_shell_test;

/// An offset counts from the start of the store.
// uses-cert: stamp GOLD 05F8-741B-72F4-5493
TEST(StoreFlashReaderTest, ReadsFromTheStoreStart)
{
    FakeFlashChipApi chip;
    const radio_shell::StoreFlashReader reader(chip);
    std::array<std::uint8_t, kSampleSize> out{};
    EXPECT_EQ(reader.read(kSampleOffset, out), kSampleSize);
    ASSERT_EQ(chip.reads().size(), 1U);
    EXPECT_EQ(chip.reads().front().address,
              radio::kStoreFlashOffset + kSampleOffset);
    EXPECT_EQ(chip.reads().front().size, kSampleSize);
    EXPECT_EQ(out.back(), 1U);
}

namespace {

/// One refused read: its error, and the chip untouched.
// uses-cert: stamp GOLD DCCD-32D2-C727-02A6
void expectRefused(std::size_t offset, std::size_t size)
{
    FakeFlashChipApi chip;
    const radio_shell::StoreFlashReader reader(chip);
    std::vector<std::uint8_t> out(size);
    EXPECT_EQ(reader.read(offset, out),
              std::unexpected(radio::RadioError::BadArgument));
    EXPECT_TRUE(chip.reads().empty());
}

}  // namespace

/// No byte outside the store is ever read.
// uses-cert: stamp GOLD DA07-B002-523F-E60A
TEST(StoreFlashReaderTest, RefusesAReadThatCrossesTheStoreEnd)
{
    expectRefused(radio::kStoreSize - kSampleSize + 1, kSampleSize);
    expectRefused(radio::kStoreSize, 1);
    expectRefused(radio::kStoreSize + 1, 0);
}

/// An offset near the integer limit cannot wrap back into the store.
// uses-cert: stamp GOLD 87F7-1F44-6098-275A
TEST(StoreFlashReaderTest, RefusesAnOffsetThatWouldWrap)
{
    expectRefused(std::numeric_limits<std::size_t>::max(), kSampleSize);
}

/// The last bytes of the store can be read.
// uses-cert: stamp GOLD 1342-439A-A827-4CDE
TEST(StoreFlashReaderTest, ReadsUpToTheStoreEnd)
{
    FakeFlashChipApi chip;
    const radio_shell::StoreFlashReader reader(chip);
    std::array<std::uint8_t, kSampleSize> out{};
    EXPECT_EQ(reader.read(radio::kStoreSize - kSampleSize, out), kSampleSize);
    EXPECT_EQ(chip.reads().size(), 1U);
}

/// A chip that fails the read is a bus error, not a read of bytes.
// uses-cert: stamp GOLD 9829-4A65-5E11-A56B
TEST(StoreFlashReaderTest, ReportsAFailedReadAsBusError)
{
    FakeFlashChipApi chip;
    chip.failWith(boot_shell::kEspFail);
    const radio_shell::StoreFlashReader reader(chip);
    std::array<std::uint8_t, kSampleSize> out{};
    EXPECT_EQ(reader.read(0, out),
              std::unexpected(radio::RadioError::Bus));
}
