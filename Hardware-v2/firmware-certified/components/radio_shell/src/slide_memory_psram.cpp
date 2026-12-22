// uses-cert: stamp-file GOLD 4544-DC33-EDDB-50D7
/// @file
/// The buffers of the slideshow in the external RAM.

#include "radio_shell/slide_memory_psram.hpp"

#include <algorithm>

namespace radio_shell {

namespace {

// uses-cert: stamp GOLD 48B6-0C56-9B8C-8BE2
void releaseAll(IPsramHeap& heap, const radio::SlideMemory& memory)
{
    for (const auto& slot : memory.slots) {
        if (!slot.empty()) {
            heap.release(slot);
        }
    }
}

}  // namespace

// uses-cert: stamp GOLD 874D-6767-6B3F-7003
SlideMemoryPsram::SlideMemoryPsram(IPsramHeap& heap)
{
    const core::Size<core::bytes> size(
        static_cast<std::int64_t>(radio::kSlideMaxBytes));
    radio::SlideMemory memory;
    std::ranges::generate(memory.slots, [&] { return heap.allocate(size); });
    if (std::ranges::any_of(memory.slots,
                            [](const auto& slot) { return slot.empty(); })) {
        releaseAll(heap, memory);
        return;
    }
    blocks_ = memory;
}

// uses-cert: stamp GOLD 2786-A3BD-5545-F131
std::optional<radio::SlideMemory> SlideMemoryPsram::memory() const noexcept
{
    return blocks_;
}

}  // namespace radio_shell
