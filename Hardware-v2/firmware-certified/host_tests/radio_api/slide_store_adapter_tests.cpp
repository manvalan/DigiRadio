// uses-cert: stamp-file GOLD 0758-E855-2D73-4271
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

// uses-cert: stamp GOLD 1F46-6A32-6DFE-B1EF
struct Rig {
    SmallSlots slots;
    radio::SlideShelf shelf{slots.memory()};
    radio_api::SlideStoreAdapter adapter{shelf};
};

// uses-cert: stamp GOLD 7F5C-8D99-7BF9-2D2E
TEST(SlideStoreAdapter, SaysNotFoundWithoutAPicture)
{
    Rig rig;

    EXPECT_EQ(rig.adapter.current().error(), api::PortFailure::NotFound);
}

// uses-cert: stamp GOLD 1B9F-137A-3737-4A53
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

// uses-cert: stamp GOLD 4AE9-60AF-CE41-9356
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
