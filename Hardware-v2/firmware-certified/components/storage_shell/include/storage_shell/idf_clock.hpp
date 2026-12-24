// uses-cert: stamp-file GOLD 9F2F-81FB-8ED3-B926
/// @file
/// ESP-IDF implementation of the clock seam. Compiled for the target only.
#pragma once

#include <cstdint>

#include "storage/yield.hpp"

namespace storage_shell {

/// Millisecond clock read from the ESP-IDF timer.
// uses-cert: stamp GOLD 0C2C-7D59-9DE9-369A
class IdfClock final : public storage::IClock {
public:
    /// Milliseconds since the boot, wrapped to 32 bits.
    [[nodiscard]] std::uint32_t nowMs() const override;
};

}  // namespace storage_shell
