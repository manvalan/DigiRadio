// uses-cert: stamp-file GOLD 4517-420D-D16F-51B8
/// @file
/// Arithmetic between absolute and relative levels.
#pragma once

#include "core/quantity.hpp"

namespace core {

/// The power level raised by a gain, such as a threshold plus its
/// hysteresis; a negative gain lowers it.
// uses-cert: stamp GOLD ADF8-4A5B-3BA6-9129
[[nodiscard]] constexpr Level<dBm> shifted(Level<dBm> level,
                                           Level<dB> gain) noexcept
{
    return Level<dBm>(level.value() + gain.value());
}

}  // namespace core
