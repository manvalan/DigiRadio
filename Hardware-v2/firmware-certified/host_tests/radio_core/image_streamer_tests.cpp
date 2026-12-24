// uses-cert: stamp-file GOLD D57E-643C-47EA-49B8
/// @file
/// Host tests of the host load of one image, piece by piece.

#include <array>

#include <gtest/gtest.h>

#include "boot_fakes.hpp"
#include "radio/image_streamer.hpp"

namespace {

/// A streamer over a fake chip.
// uses-cert: stamp GOLD 16F8-C0BC-88BF-9C21
struct Rig {
    radio_test::Bench bench;
    radio::CtsWaiter waiter{bench.chip, bench.time, bench.time, nullptr};
    radio::SiTransport transport{bench.chip, waiter};
    std::array<std::uint8_t, radio_test::kChunk> scratch{};
    radio::BootDeadline deadline{bench.time};
    radio::ImageStreamer streamer{transport, deadline, scratch};
};

}  // namespace

/// An image one byte longer than two pieces needs three host loads.
// uses-cert: stamp GOLD 3D3A-DA8B-8569-41CE
TEST(ImageStreamer, CutsTheImageInPieces)
{
    Rig rig;
    const radio_test::FakeImage image(radio_test::kThreeChunkSize);
    EXPECT_TRUE(rig.streamer.load(image).has_value());
    ASSERT_EQ(rig.bench.chip.loads().size(),
              radio_test::kThreeChunkTransfers.size());
    EXPECT_TRUE(std::ranges::equal(
        radio_test::sizesOf(rig.bench.chip.loads()),
        radio_test::kThreeChunkTransfers));
}

/// An image that reads short is a bus error.
// uses-cert: stamp GOLD E395-E633-3930-C536
TEST(ImageStreamer, ShortReadIsBusError)
{
    Rig rig;
    radio_test::FakeImage image(radio_test::kPatchSize);
    image.breakReads();
    const auto result = rig.streamer.load(image);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Bus);
    EXPECT_TRUE(rig.bench.chip.loads().empty());
}

/// A refused piece stops the load.
// uses-cert: stamp GOLD D836-0E86-3319-B65C
TEST(ImageStreamer, StopsOnARefusedPiece)
{
    Rig rig;
    rig.bench.chip.script().refused = radio_test::kSeenHostLoad;
    const radio_test::FakeImage image(radio_test::kThreeChunkSize);
    const auto result = rig.streamer.load(image);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::CommandRejected);
    EXPECT_EQ(rig.bench.chip.loads().size(), 1);
}

/// No piece follows once the boot has taken too long.
// uses-cert: stamp GOLD 94FC-9842-000C-8E16
TEST(ImageStreamer, StopsAfterTheBootLimit)
{
    Rig rig;
    rig.bench.chip.script().writeMs = radio_test::kSlowTransferMs;
    const radio_test::FakeImage image(radio_test::kThreeChunkSize *
                                      radio_test::kPatchSize);
    const auto result = rig.streamer.load(image);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), radio::RadioError::Timeout);
    const std::size_t all = radio_test::kThreeChunkTransfers.size() *
                            radio_test::kPatchSize;
    EXPECT_LT(rig.bench.chip.loads().size(), all);
}
