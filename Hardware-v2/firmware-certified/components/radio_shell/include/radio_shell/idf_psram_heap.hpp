// uses-cert: stamp-file GOLD CC17-82AF-BB40-F282
/// @file
/// The external RAM of the board.
#pragma once

#include "radio_shell/psram_heap.hpp"

namespace radio_shell {

/// heap_caps over MALLOC_CAP_SPIRAM.
// uses-cert: stamp GOLD D30A-DE15-7C38-AE4C
class IdfPsramHeap final : public IPsramHeap {
public:
    /// A block of the external RAM.
    [[nodiscard]] std::span<std::byte> allocate(
        core::Size<core::bytes> size) override;
    /// Frees the block.
    void release(std::span<std::byte> block) override;
};

}  // namespace radio_shell
