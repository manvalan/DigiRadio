// uses-cert: stamp-file GOLD 3F2E-4944-0339-2CEF
/// @file
/// Host tests of the buffers of the slideshow.

#include <vector>

#include <gtest/gtest.h>

#include "radio_shell/slide_memory_psram.hpp"

namespace {

/// A heap that stops after some blocks.
// uses-cert: stamp GOLD D705-FD1E-9A77-C890
class CountingHeap final : public radio_shell::IPsramHeap {
public:
    // uses-cert: stamp GOLD 8AB1-C7BB-4CE5-5E3B
    [[nodiscard]] std::span<std::byte> allocate(
        core::Size<core::bytes> size) override
    {
        if (blocks.size() == limit) {
            return {};
        }
        blocks.emplace_back(static_cast<std::size_t>(size.value()));
        return blocks.back();
    }

    // uses-cert: stamp GOLD F91F-9A3C-32FF-BF64
    void release(std::span<std::byte>) override { ++released; }

    std::size_t limit{radio::kSlideSlots};
    std::size_t released{0};
    std::vector<std::vector<std::byte>> blocks{};
};

// uses-cert: stamp GOLD A59B-C403-F507-4D8F
TEST(SlideMemoryPsram, AllocatesThreeSlotsOnce)
{
    CountingHeap heap;
    const radio_shell::SlideMemoryPsram psram{heap};
    const auto first = psram.memory();
    const auto second = psram.memory();
    ASSERT_TRUE(first && second);
    EXPECT_EQ(heap.blocks.size(), radio::kSlideSlots);
    for (const auto& slot : first->slots) {
        EXPECT_EQ(slot.size(), radio::kSlideMaxBytes);
    }
}

// uses-cert: stamp GOLD 817D-3970-B88C-446A
TEST(SlideMemoryPsram, KeepsNothingWhenABlockIsMissing)
{
    CountingHeap heap;
    heap.limit = 2;
    const radio_shell::SlideMemoryPsram psram{heap};
    EXPECT_FALSE(psram.memory());
    EXPECT_EQ(heap.released, 2U);
}

}  // namespace
