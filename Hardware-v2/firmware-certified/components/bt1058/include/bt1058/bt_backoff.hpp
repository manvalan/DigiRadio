// uses-cert: stamp-file GOLD 724A-8495-9134-709C
/// @file
/// The growing pauses between the tries on a module that does not answer.
#pragma once

#include <cstddef>

#include "core/point.hpp"

namespace bt1058 {

/// Counts the failures in a row and gives the pause of kBtRetryPausesMs
/// that goes with them.
// uses-cert: stamp GOLD D396-D814-BDC7-C674
class BtBackoff {
public:
    /// One more failure in a row.
    void grow() noexcept;

    /// The module answered, or lost its power: starts over.
    void reset() noexcept;

    /// The pause to wait after the last failure.
    [[nodiscard]] core::Delay<core::ms> pause() const noexcept;

    /// Whether the last try failed.
    [[nodiscard]] bool hasFailed() const noexcept;

private:
    std::size_t failures_ = 0;
};

}  // namespace bt1058
