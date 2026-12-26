// uses-cert: stamp-file GOLD 7CC6-B5B4-4E7A-2D01
/// @file
/// LateSlideStore before and after the radio is attached.
#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>
#include <thread>

#include "composition/late_slide_store.hpp"

namespace {

using api::PortFailure;
using api::SlideId;
using Bytes = core::Size<core::bytes>;

/// A slide of two bytes, {1, 2}, that hands them from the offset asked.
// uses-cert: stamp GOLD 3882-F377-38CA-6649
class TwoByteSlide final : public api::ISlideStore {
public:
    // uses-cert: stamp GOLD 8B6F-F5B5-120B-809F
    [[nodiscard]] std::expected<api::SlideInfo, PortFailure> current()
        const override
    {
        return api::SlideInfo{SlideId{1}, api::ImageType::Png,
                              Bytes{kBytes.size()}};
    }

    // uses-cert: stamp GOLD 7CB4-7ECF-499D-4877
    [[nodiscard]] std::expected<Bytes, PortFailure> read(
        SlideId /*slide*/, Bytes offset,
        std::span<std::byte> out) const override
    {
        const auto from = std::span{kBytes}.subspan(offset.value());
        const std::size_t count = std::min(from.size(), out.size());
        std::copy_n(from.begin(), count, out.begin());
        return Bytes{count};
    }

private:
    static constexpr std::array kBytes{std::byte{1}, std::byte{2}};
};

}  // namespace

// uses-cert: stamp GOLD A6A5-F99F-F124-9576
TEST(LateSlideStore, ThereIsNoSlideBeforeTheRadio)
{
    const composition::LateSlideStore store;
    std::array<std::byte, 2> out{};

    EXPECT_EQ(store.current().error(), PortFailure::NotFound);
    EXPECT_EQ(store.read(SlideId{1}, Bytes{0}, out).error(),
              PortFailure::NotFound);
}

// uses-cert: stamp GOLD F5B6-4BCA-3E71-BDD6
TEST(LateSlideStore, AfterTheRadioItTellsItsSlide)
{
    const TwoByteSlide slide;
    composition::LateSlideStore store;
    store.attach(slide);

    const auto info = store.current();
    ASSERT_TRUE(info.has_value());
    EXPECT_EQ(info->id, SlideId{1});
    EXPECT_EQ(info->type, api::ImageType::Png);
    EXPECT_EQ(info->size.value(), 2U);
}

// uses-cert: stamp GOLD E532-0653-8261-9024
TEST(LateSlideStore, AfterTheRadioTheBytesAreReadInPieces)
{
    const TwoByteSlide slide;
    composition::LateSlideStore store;
    store.attach(slide);
    std::array<std::byte, 1> piece{};

    ASSERT_EQ(store.read(SlideId{1}, Bytes{0}, piece)->value(), 1U);
    EXPECT_EQ(piece.front(), std::byte{1});
    ASSERT_EQ(store.read(SlideId{1}, Bytes{1}, piece)->value(), 1U);
    EXPECT_EQ(piece.front(), std::byte{2});
}

// uses-cert: stamp GOLD 7FA7-C8F9-4734-617E
TEST(LateSlideStore, AReaderOnAnotherTaskSeesTheAttach)
{
    // The slide route reads from the server task while the start attaches
    // from the boot task: the pointer is atomic.
    const TwoByteSlide slide;
    composition::LateSlideStore store;

    std::thread reader([&store] {
        const auto info = store.current();
        if (!info.has_value()) {
            EXPECT_EQ(info.error(), PortFailure::NotFound);
        }
    });
    store.attach(slide);
    reader.join();
    EXPECT_TRUE(store.current().has_value());
}
