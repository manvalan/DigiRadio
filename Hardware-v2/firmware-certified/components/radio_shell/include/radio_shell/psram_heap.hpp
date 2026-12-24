// uses-cert: stamp-file GOLD FD38-A1C0-DEC6-E22C
/// @file
/// Port of the external RAM.
#pragma once

#include <cstddef>
#include <span>

#include "core/quantity.hpp"

namespace radio_shell {

/// Gives blocks of the external RAM.
// uses-cert: stamp GOLD 429E-F08A-7532-F359
class IPsramHeap {
public:
    /// Lets the concrete heap release its resources.
    virtual ~IPsramHeap() = default;

    /// A block of this size, empty when there is none.
    [[nodiscard]] virtual std::span<std::byte> allocate(
        core::Size<core::bytes> size) = 0;

    /// Gives a block back.
    virtual void release(std::span<std::byte> block) = 0;
};

}  // namespace radio_shell
