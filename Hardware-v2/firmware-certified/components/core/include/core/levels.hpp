// uses-cert: stamp-file GOLD 1B43-9748-558E-28C2
/// @file
/// Arithmetic between absolute and relative levels.
#pragma once

#include "core/quantity.hpp"

namespace core {

/// The power level raised by a gain, such as a threshold plus its
/// hysteresis; a negative gain lowers it.
// uses-cert: stamp GOLD 98EB-AB49-52F9-37A1
[[nodiscard]] constexpr Level<dBm> shifted(Level<dBm> level,
                                           Level<dB> gain) noexcept
{
    return Level<dBm>(level.value() + gain.value());
}

}  // namespace core
