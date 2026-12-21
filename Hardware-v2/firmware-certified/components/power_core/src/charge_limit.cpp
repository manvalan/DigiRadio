// uses-cert: stamp-file GOLD 70A5-7E04-4B71-A661
/// @file
/// Conversion of a charge current into the charger code.
#include "power/charge_limit.hpp"

#include "power/bq25896_registers.hpp"

namespace power {

// uses-cert: stamp GOLD A914-012A-695C-C759
platform::PlatformResult<ChargeLimit> ChargeLimit::fromMilliamps(
    std::uint32_t ma)
{
    if (ma > kMaxChargeMa) {
        return std::unexpected(platform::PlatformError::BadArgument);
    }
    return ChargeLimit{static_cast<std::uint8_t>(ma / kIchgStepMa)};
}

// uses-cert: stamp GOLD 10D5-9AC0-F8E6-2550
std::uint8_t ChargeLimit::ichgCode() const noexcept
{
    return code_;
}

// uses-cert: stamp GOLD 7113-F424-3965-6BD5
std::uint32_t ChargeLimit::milliamps() const noexcept
{
    return code_ * kIchgStepMa;
}

}  // namespace power
