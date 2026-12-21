// uses-cert: stamp-file GOLD CAF8-1AFA-D9F1-8CF5
/// @file
/// Host tests of the reading of the image store state.

#include <array>
#include <cstddef>
#include <cstdint>

#include <gtest/gtest.h>

#include "fake_flash_reader.hpp"
#include "image_test_constants.hpp"
#include "radio/store_inspector.hpp"
#include "store_test_constants.hpp"

namespace {

/// The report of a flash, read through a small scratch buffer.
// uses-cert: stamp GOLD 74D4-2C5B-BA42-07C0
radio::StoreReport inspect(const radio::IFlashReader& flash)
{
    std::array<std::uint8_t, radio_test::kInspectScratch> scratch{};
    return radio::inspectStore(flash, scratch);
}

}  // namespace

/// Erased flash, or a flash that gives no header, holds no store.
// uses-cert: stamp GOLD A288-BD4C-5AA6-E27F
TEST(StoreInspector, ReportsAnErasedStoreAsAbsent)
{
    radio_test::FakeFlashReader flash;
    flash.erase();
    EXPECT_EQ(inspect(flash).state, radio::StoreState::Absent);
    flash.cutAt(0);
    EXPECT_EQ(inspect(flash).state, radio::StoreState::Absent);
}

/// A good store is valid, with the identity of every image.
// uses-cert: stamp GOLD 1327-DB40-9AFC-6964
TEST(StoreInspector, TellsTheIdentityOfEveryImage)
{
    const radio_test::FakeFlashReader flash;
    const radio::StoreReport report = inspect(flash);
    EXPECT_EQ(report.state, radio::StoreState::Valid);
    for (std::size_t i = 0; i < radio::kStoreBlobCount; ++i) {
        EXPECT_EQ(report.images[i].size, radio_test::kImageSizes[i]);
        EXPECT_EQ(report.images[i].crc32, radio_test::kImageCrcs[i]);
        EXPECT_TRUE(report.images[i].ok);
    }
}
