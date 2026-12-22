// uses-cert: stamp-file GOLD 287E-AD49-E079-9D89
/// @file
/// Port of the external RAM.
#pragma once

#include <cstddef>
#include <span>

#include "core/quantity.hpp"

namespace radio_shell {

/// Gives blocks of the external RAM.
// uses-cert: stamp GOLD D2B0-4175-FCF2-59DD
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
