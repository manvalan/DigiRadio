// uses-cert: stamp-file GOLD 6C33-2BA6-F94F-7998
/// @file
/// Host tests of the slide port over the shelf.

#include <algorithm>
#include <array>

#include <gtest/gtest.h>

#include "../radio_core/slide_buffers.hpp"
#include "radio_api/slide_store_adapter.hpp"
#include "slide_store_values.hpp"

namespace {

using namespace radio_test;

using Picture = std::array<std::byte, kPicture>;

constexpr core::Size<core::bytes> kStart{0};

// uses-cert: stamp GOLD B9A6-8337-105B-0D61
struct Rig {
    SmallSlots slots;
    radio::SlideShelf shelf{slots.memory()};
    radio_api::SlideStoreAdapter adapter{shelf};
};

// uses-cert: stamp GOLD 0D8D-78C0-D8C9-CB93
TEST(SlideStoreAdapter, SaysNotFoundWithoutAPicture)
{
    Rig rig;

    EXPECT_EQ(rig.adapter.current().error(), api::PortFailure::NotFound);
}

// uses-cert: stamp GOLD 6651-EF26-02E3-A0F0
TEST(SlideStoreAdapter, DescribesAndReadsThePictureOnShow)
{
    Rig rig;
    ASSERT_TRUE(publishFilled(rig.shelf, kSlideByte));
    const auto slide = rig.adapter.current();
    ASSERT_TRUE(slide);
    Picture out{};

    const auto count = rig.adapter.read(slide->id, kStart, out);

    ASSERT_TRUE(count);
    EXPECT_EQ(count->value(), slide->size.value());
    EXPECT_EQ(slide->type, api::ImageType::Jpeg);
    EXPECT_TRUE(std::ranges::all_of(
        out, [](std::byte b) { return b == kSlideByte; }));
    EXPECT_EQ(rig.adapter.read(slide->id, slide->size, out)->value(), 0);
}

// uses-cert: stamp GOLD 1578-69B1-C8A8-DF72
TEST(SlideStoreAdapter, SaysNotFoundForAPictureGone)
{
    Rig rig;
    ASSERT_TRUE(publishFilled(rig.shelf, kSlideByte));
    const auto slide = rig.adapter.current();
    rig.shelf.withdraw();
    Picture out{};

    const auto count = rig.adapter.read(slide->id, kStart, out);

    ASSERT_FALSE(count);
    EXPECT_EQ(count.error(), api::PortFailure::NotFound);
}

}  // namespace
