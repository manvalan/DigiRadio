// uses-cert: stamp-file GOLD 9163-073C-7DAF-9B63
/// @file
/// Host tests of the buffers of the slideshow.

#include <vector>

#include <gtest/gtest.h>

#include "radio_shell/slide_memory_psram.hpp"

namespace {

/// A heap that stops after some blocks.
// uses-cert: stamp GOLD CDE9-654C-22B1-C9AF
class CountingHeap final : public radio_shell::IPsramHeap {
public:
    // uses-cert: stamp GOLD D74C-910F-1CE1-8907
    [[nodiscard]] std::span<std::byte> allocate(
        core::Size<core::bytes> size) override
    {
        if (blocks.size() == limit) {
            return {};
        }
        blocks.emplace_back(static_cast<std::size_t>(size.value()));
        return blocks.back();
    }

    // uses-cert: stamp GOLD B070-7C96-A29E-613B
    void release(std::span<std::byte>) override { ++released; }

    std::size_t limit{radio::kSlideSlots};
    std::size_t released{0};
    std::vector<std::vector<std::byte>> blocks{};
};

// uses-cert: stamp GOLD 9BBB-426F-3DAC-57FD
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

// uses-cert: stamp GOLD BA0B-C464-BF2F-EC5C
TEST(SlideMemoryPsram, KeepsNothingWhenABlockIsMissing)
{
    CountingHeap heap;
    heap.limit = 2;
    const radio_shell::SlideMemoryPsram psram{heap};
    EXPECT_FALSE(psram.memory());
    EXPECT_EQ(heap.released, 2U);
}

}  // namespace
