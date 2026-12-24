// uses-cert: stamp-file GOLD B7F1-752E-B802-0412
/// @file
/// The buffers of the slideshow in the external RAM.
#pragma once

#include <optional>

#include "radio/slide_types.hpp"
#include "radio_shell/psram_heap.hpp"

namespace radio_shell {

/// Allocates the three slots once, when built; they are never freed. When a
/// block is missing it keeps none.
// uses-cert: stamp GOLD 964D-1912-AD44-DA8A
class SlideMemoryPsram {
public:
    /// Takes the blocks from the heap, which is not used afterwards.
    explicit SlideMemoryPsram(IPsramHeap& heap);

    /// The buffers, nothing when the external RAM did not give them.
    [[nodiscard]] std::optional<radio::SlideMemory> memory() const noexcept;

private:
    std::optional<radio::SlideMemory> blocks_{};
};

}  // namespace radio_shell
