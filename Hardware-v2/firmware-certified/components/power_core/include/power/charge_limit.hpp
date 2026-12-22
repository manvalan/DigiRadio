// uses-cert: stamp-file GOLD 0385-21CB-56CA-387E
/// @file
/// Charge current that the board may ask of the charger.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"
#include "platform/platform_error.hpp"
#include "power/bq25896_registers.hpp"

namespace power {

/// A fast charge current that is never above kMaxCharge. It can only be
/// built through make, so holding one proves that it is safe.
// uses-cert: stamp GOLD 0B29-64EE-21F5-56D4
class ChargeLimit {
public:
    /// Limit for the requested current, rounded down to the charger step.
    /// A negative request or one above kMaxCharge fails with BadArgument.
    [[nodiscard]] static platform::PlatformResult<ChargeLimit> make(
        core::Current<core::mA> requested);

    /// Value of the ICHG field of REG04.
    [[nodiscard]] ChargerByte ichgCode() const noexcept;

    /// Current that the code stands for.
    [[nodiscard]] core::Current<core::mA> current() const noexcept;

private:
    /// Takes a code that make has checked.
    // uses-cert: stamp GOLD FE15-EBC1-0D39-D7D5
    explicit ChargeLimit(std::uint8_t code) noexcept : code_{code} {}

    std::uint8_t code_;
};

}  // namespace power
