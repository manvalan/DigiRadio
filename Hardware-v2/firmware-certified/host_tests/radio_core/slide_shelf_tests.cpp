// uses-cert: stamp-file GOLD BE36-3CA2-B4B2-9A18
/// @file
/// Host tests of the shelf of the pictures.

#include <algorithm>
#include <array>
#include <thread>

#include <gtest/gtest.h>

#include "slide_buffers.hpp"

namespace {

using namespace radio_test;

constexpr core::Size<core::bytes> kStart{0};
constexpr std::byte kFirst{1};
constexpr std::byte kSecond{2};

using Picture = std::array<std::byte, kPicture>;

/// A shelf over small slots.
// uses-cert: stamp GOLD 96F9-5670-5742-B6E3
struct Rig {
    SmallSlots slots;
    radio::SlideShelf shelf{slots.memory()};

    /// Publishes a picture of one value and gives its number.
    // uses-cert: stamp GOLD C0B4-1C9A-9B8C-750B
    radio::SlideId show(std::byte value)
    {
        EXPECT_TRUE(publishFilled(shelf, value));
        return shelf.current()->id;
    }

    /// Whether the picture reads as this value all over.
    // uses-cert: stamp GOLD 91D2-5003-18FC-BEAB
    bool reads(radio::SlideId id, std::byte value)
    {
        Picture out{};
        const auto count = shelf.read(id, kStart, out);
        return count && std::ranges::all_of(
                            out, [&](std::byte b) { return b == value; });
    }
};

// uses-cert: stamp GOLD 50F1-A891-26AA-9560
TEST(SlideShelf, IsEmptyAtFirst)
{
    Rig rig;
    EXPECT_FALSE(rig.shelf.current());
    EXPECT_FALSE(rig.shelf.lease());
}

// uses-cert: stamp GOLD E7CE-13C7-1A8E-7FC2
TEST(SlideShelf, WithoutBuffersThereIsNoSlot)
{
    radio::SlideShelf shelf{radio::SlideMemory{}};
    EXPECT_FALSE(shelf.claimDraft());
}

// uses-cert: stamp GOLD AAC0-A79C-F463-11B6
TEST(SlideShelf, NumbersGrowAndTheOneBeforeStaysReadable)
{
    Rig rig;
    const auto first = rig.show(kFirst);
    const auto second = rig.show(kSecond);
    EXPECT_EQ(first, radio::SlideId{1});
    EXPECT_EQ(second, radio::SlideId{2});
    EXPECT_TRUE(rig.reads(first, kFirst));
    EXPECT_TRUE(rig.reads(second, kSecond));
}

// uses-cert: stamp GOLD 8FF3-92A0-25D7-25B1
TEST(SlideShelf, AnOldNumberFailsAfterTwoMorePictures)
{
    Rig rig;
    const auto first = rig.show(kFirst);
    rig.show(kSecond);
    EXPECT_EQ(rig.show(kSecond), radio::SlideId{kThirdId});
    EXPECT_FALSE(rig.reads(first, kFirst));
}

// uses-cert: stamp GOLD F6FF-5F0B-A23D-90F2
TEST(SlideShelf, ReadsFromAnOffsetAndStopsAtTheEnd)
{
    Rig rig;
    const auto id = rig.show(kFirst);
    Picture out{};
    const core::Size<core::bytes> half{kHalfPicture};
    EXPECT_EQ(rig.shelf.read(id, half, out)->value(), kHalfPicture);
    const core::Size<core::bytes> end{kPicture};
    EXPECT_EQ(rig.shelf.read(id, end, out)->value(), 0);
    EXPECT_FALSE(rig.shelf.read(id, end + core::Size<core::bytes>(1), out));
}

// uses-cert: stamp GOLD 438D-6FE4-F934-0CF8
TEST(SlideShelf, WithdrawHidesEveryPicture)
{
    Rig rig;
    const auto first = rig.show(kFirst);
    const auto second = rig.show(kSecond);
    rig.shelf.withdraw();
    EXPECT_FALSE(rig.shelf.current());
    EXPECT_FALSE(rig.reads(first, kFirst));
    EXPECT_FALSE(rig.reads(second, kSecond));
}

// uses-cert: stamp GOLD 15D6-D73C-AF2A-B5E8
TEST(SlideShelf, ALentSlotIsNotFilledAgain)
{
    Rig rig;
    rig.show(kFirst);
    const auto lease = rig.shelf.lease();
    ASSERT_TRUE(lease);
    for (std::size_t turn = 0; turn < radio::kSlideSlots * 2; ++turn) {
        rig.show(kSecond);
    }
    EXPECT_EQ(lease->info().id, radio::SlideId{1});
    ASSERT_EQ(lease->bytes().size(), kPicture);
    EXPECT_EQ(lease->bytes().front(), kFirst);
}

// uses-cert: stamp GOLD 8330-BC10-61A7-DE44
TEST(SlideShelf, AReturnedSlotIsFreeAgain)
{
    Rig rig;
    rig.show(kFirst);
    std::array<std::byte*, radio::kSlideSlots> used{};
    {
        const auto lease = rig.shelf.lease();
        rig.show(kSecond);
        rig.show(kSecond);
    }
    for (std::byte*& slot : used) {
        slot = rig.shelf.claimDraft()->bytes.data();
        rig.show(kSecond);
    }
    std::ranges::sort(used);
    EXPECT_EQ(std::ranges::adjacent_find(used), used.end());
}

// uses-cert: stamp GOLD 9C10-711A-B019-2263
TEST(SlideShelf, IsReadAndLentWhilePublished)
{
    Rig rig;
    rig.show(kFirst);
    std::thread reader([&] {
        for (std::size_t turn = 0; turn < kRaces; ++turn) {
            const auto now = rig.shelf.current();
            Picture out{};
            static_cast<void>(rig.shelf.read(now->id, kStart, out));
            const auto lease = rig.shelf.lease();
            EXPECT_EQ(lease->bytes().front(), lease->bytes().back());
        }
    });
    for (std::size_t turn = 0; turn < kRaces; ++turn) {
        static_cast<void>(publishFilled(rig.shelf, kSecond));
    }
    reader.join();
}

}  // namespace
