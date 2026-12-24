// uses-cert: stamp-file GOLD 0751-93F6-37B2-1C67
/// @file
/// Host tests of the reading of the image store state.

#include <array>
#include <cstddef>
#include <cstdint>

#include <gtest/gtest.h>

#include "store_test_values.hpp"
#include "fake_flash_reader.hpp"
#include "image_test_constants.hpp"
#include "radio/store_inspector.hpp"
#include "store_test_constants.hpp"

namespace {

/// The report of a flash, read through a small scratch buffer.
// uses-cert: stamp GOLD 66E4-E8E7-0EF6-8824
radio::StoreReport inspect(const radio::IFlashReader& flash)
{
    std::array<std::uint8_t, radio_test::kInspectScratch> scratch{};
    return radio::inspectStore(flash, scratch);
}

}  // namespace

/// Erased flash, or a flash that gives no header, holds no store.
// uses-cert: stamp GOLD B023-1418-A190-C1FE
TEST(StoreInspector, ReportsAnErasedStoreAsAbsent)
{
    radio_test::FakeFlashReader flash;
    flash.erase();
    EXPECT_EQ(inspect(flash).state, radio::StoreState::Absent);
    flash.cutAt(0);
    EXPECT_EQ(inspect(flash).state, radio::StoreState::Absent);
}

/// A good store is valid, with the identity of every image.
// uses-cert: stamp GOLD B05B-965C-2CA4-FE53
TEST(StoreInspector, TellsTheIdentityOfEveryImage)
{
    const radio_test::FakeFlashReader flash;
    const radio::StoreReport report = inspect(flash);
    EXPECT_EQ(report.state, radio::StoreState::Valid);
    for (std::size_t i = 0; i < radio::kStoreBlobCount; ++i) {
        EXPECT_EQ(report.images[i].size,
                  radio_test::sizeOf(radio_test::kImageSizes[i]));
        EXPECT_EQ(report.images[i].crc32,
                  radio_test::crcOf(radio_test::kImageCrcs[i]));
        EXPECT_EQ(report.images[i].verdict,
              radio::ImageVerdict::Good);
    }
}

/// One changed byte makes the store crc_bad and marks that image only.
// uses-cert: stamp GOLD 15FE-DB40-D8E7-F0E9
TEST(StoreInspector, MarksTheImageWhoseCrcDiffers)
{
    radio_test::FakeFlashReader flash;
    flash.flip(radio_test::kMidSecondImage);
    const radio::StoreReport report = inspect(flash);
    EXPECT_EQ(report.state, radio::StoreState::CrcBad);
    EXPECT_EQ(report.images.front().verdict,
              radio::ImageVerdict::Good);
    EXPECT_EQ(report.images[1].verdict,
              radio::ImageVerdict::Bad);
    EXPECT_EQ(report.images.back().verdict,
              radio::ImageVerdict::Good);
}

/// An image that cannot be read to its end is not ok either.
// uses-cert: stamp GOLD 05B5-1BBB-B580-4465
TEST(StoreInspector, MarksAnImageCutShort)
{
    radio_test::FakeFlashReader flash;
    flash.cutAt(radio_test::kImageOffsets.back() + 1);
    const radio::StoreReport report = inspect(flash);
    EXPECT_EQ(report.state, radio::StoreState::CrcBad);
    EXPECT_EQ(report.images.back().verdict,
              radio::ImageVerdict::Bad);
}

/// An image that is not a whole number of words is not ok, though its CRC
/// agrees: the chip takes words only.
// uses-cert: stamp GOLD A9FE-F114-00A2-C401
TEST(StoreInspector, MarksAnImageThatIsNotWordAligned)
{
    radio_test::FakeFlashReader flash;
    flash.setHeader(radio_test::kUnalignedSizeHeader);
    const radio::StoreReport report = inspect(flash);
    EXPECT_EQ(report.state, radio::StoreState::CrcBad);
    EXPECT_EQ(report.images.front().verdict,
              radio::ImageVerdict::Good);
    EXPECT_EQ(report.images.back().verdict,
              radio::ImageVerdict::Bad);
}
