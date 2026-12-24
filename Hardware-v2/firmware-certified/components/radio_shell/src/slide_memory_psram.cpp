// uses-cert: stamp-file GOLD EEEB-DE94-084E-9DFF
/// @file
/// The buffers of the slideshow in the external RAM.

#include "radio_shell/slide_memory_psram.hpp"

#include <algorithm>

namespace radio_shell {

namespace {

// uses-cert: stamp GOLD 7FB5-9806-3D82-5160
void releaseAll(IPsramHeap& heap, const radio::SlideMemory& memory)
{
    for (const auto& slot : memory.slots) {
        if (!slot.empty()) {
            heap.release(slot);
        }
    }
}

}  // namespace

// uses-cert: stamp GOLD 6ADE-3F03-D83C-54CA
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

// uses-cert: stamp GOLD D961-91B5-7491-74C4
std::optional<radio::SlideMemory> SlideMemoryPsram::memory() const noexcept
{
    return blocks_;
}

}  // namespace radio_shell
