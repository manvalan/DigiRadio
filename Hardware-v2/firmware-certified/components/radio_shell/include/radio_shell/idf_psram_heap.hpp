// uses-cert: stamp-file GOLD 0C3C-7CE8-C2BB-BF84
/// @file
/// The external RAM of the board.
#pragma once

#include "radio_shell/psram_heap.hpp"

namespace radio_shell {

/// heap_caps over MALLOC_CAP_SPIRAM.
// uses-cert: stamp GOLD 3CDE-75FC-C736-CAF4
class IdfPsramHeap final : public IPsramHeap {
public:
    /// A block of the external RAM.
    [[nodiscard]] std::span<std::byte> allocate(
        core::Size<core::bytes> size) override;
    /// Frees the block.
    void release(std::span<std::byte> block) override;
};

}  // namespace radio_shell
