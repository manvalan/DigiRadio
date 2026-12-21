// uses-cert: stamp-file GOLD 4B77-DF45-4F75-518B
/// @file
/// ESP-IDF implementation of the clock seam. Compiled for the target only.
#pragma once

#include <cstdint>

#include "storage/yield.hpp"

namespace storage_shell {

/// Millisecond clock read from the ESP-IDF timer.
// uses-cert: stamp GOLD 92C2-5FD4-57B0-0B88
class IdfClock final : public storage::IClock {
public:
    /// Milliseconds since the boot, wrapped to 32 bits.
    [[nodiscard]] std::uint32_t nowMs() const override;
};

}  // namespace storage_shell
