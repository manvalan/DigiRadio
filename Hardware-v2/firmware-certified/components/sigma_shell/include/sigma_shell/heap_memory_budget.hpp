// uses-cert: stamp-file GOLD 807E-B325-5768-AF28
/// @file
/// Room left in the ESP-IDF heap. Compiled for the target only.
#pragma once

#include "dsp/bridge_ports.hpp"

namespace sigma_shell {

/// Asks the heap allocator.
// uses-cert: stamp GOLD E8BF-36A6-59C4-07CC
class HeapMemoryBudget final : public dsp::IMemoryBudget {
public:
    /// The largest block of byte-addressable heap free now.
    [[nodiscard]] dsp::ByteCount largestFreeBlock() const override;
};

}  // namespace sigma_shell
