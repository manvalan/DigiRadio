// uses-cert: stamp-file GOLD 7A0E-DD19-91F3-E9B8
/// @file
/// The buffer of a downloaded image, in external RAM.
#pragma once

#include <cstddef>
#include <memory>
#include <span>

#include "recovery_shell/esp_heap_api.hpp"

namespace recovery_shell {

/// One block of PSRAM, freed when it is cleared, replaced or destroyed.
// uses-cert: stamp GOLD 8BC5-452C-8C97-9860
class PsramImage {
public:
    /// Takes its blocks from the seam, which must outlive the image.
    explicit PsramImage(IEspHeapApi& heap) noexcept;

    /// A block of that size in place of the earlier one, or none when there
    /// is no room.
    void reserve(std::size_t bytes);

    /// The block reserved last, empty when there is none.
    [[nodiscard]] std::span<std::byte> bytes() const noexcept;

    /// Frees the block.
    void clear() noexcept;

private:
    /// Gives a block back to the seam it came from.
    // uses-cert: stamp GOLD E5EA-C60A-CF12-5D1B
    struct Release {
        /// The seam.
        IEspHeapApi* heap;
        /// Frees the block.
        void operator()(std::byte* block) const noexcept;
    };

    std::unique_ptr<std::byte, Release> block_;
    std::size_t size_ = 0;
};

}  // namespace recovery_shell
