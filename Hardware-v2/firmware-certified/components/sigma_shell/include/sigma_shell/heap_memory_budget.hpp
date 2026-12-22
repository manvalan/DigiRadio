// uses-cert: stamp-file GOLD 36EB-17A6-16FF-8986
/// @file
/// Room left in the ESP-IDF heap. Compiled for the target only.
#pragma once

#include "dsp/bridge_ports.hpp"

namespace sigma_shell {

/// Asks the heap allocator.
// uses-cert: stamp GOLD 617F-4D59-6312-39A5
class HeapMemoryBudget final : public dsp::IMemoryBudget {
public:
    /// The largest block of byte-addressable heap free now.
    [[nodiscard]] dsp::ByteCount largestFreeBlock() const override;
};

}  // namespace sigma_shell
