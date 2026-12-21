// uses-cert: stamp-file GOLD B80A-5024-92F2-3B31
/// @file
/// Port that reads the time since boot.
#pragma once

#include <cstdint>

namespace dsp {

/// Millisecond clock. It may wrap; users compare readings by difference.
// uses-cert: stamp GOLD 2685-BFDD-55F9-D0D9
class IDspClock {
public:
    /// Lets the concrete clock release its resources.
    virtual ~IDspClock() = default;

    /// Milliseconds now.
    [[nodiscard]] virtual std::uint32_t nowMs() const = 0;
};

}  // namespace dsp
