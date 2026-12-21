// uses-cert: stamp-file GOLD 6E7E-BFE5-FC3A-DE12
/// @file
/// Host tests of the store reader: addresses, bounds and flash failure.

#include <array>
#include <cstdint>
#include <gtest/gtest.h>

#include "fake_flash_chip_api.hpp"
#include "radio/image_store_constants.hpp"
#include "radio_shell/store_flash_reader.hpp"
#include "radio_shell_test_constants.hpp"

using namespace radio_shell_test;

/// An offset counts from the start of the store.
// uses-cert: stamp GOLD DC90-8852-2CB5-1E41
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
