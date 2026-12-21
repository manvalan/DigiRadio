// uses-cert: stamp-file GOLD 02CB-0538-A626-3B3F
/// @file
/// Charge current that the board may ask of the charger.
#pragma once

#include <cstdint>

#include "platform/platform_error.hpp"

namespace power {

/// A fast charge current that is never above kMaxChargeMa. It can only be
/// built through fromMilliamps, so holding one proves that it is safe.
// uses-cert: stamp GOLD 69B8-E663-A910-8338
class ChargeLimit {
public:
    /// Limit for the requested current, rounded down to the charger step.
    /// A request above kMaxChargeMa fails with BadArgument.
    [[nodiscard]] static platform::PlatformResult<ChargeLimit> fromMilliamps(
        std::uint32_t ma);

    /// Value of the ICHG field of REG04.
    [[nodiscard]] std::uint8_t ichgCode() const noexcept;

    /// Current that the code stands for, in mA.
    [[nodiscard]] std::uint32_t milliamps() const noexcept;

private:
    /// Takes a code that fromMilliamps has checked.
    // uses-cert: stamp GOLD FE15-EBC1-0D39-D7D5
    explicit ChargeLimit(std::uint8_t code) noexcept : code_{code} {}

    std::uint8_t code_;
};

}  // namespace power
