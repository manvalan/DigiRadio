// uses-cert: stamp-file GOLD B075-6C50-3C06-E155
/// @file
/// Conversion of a charge current into the charger code.
#include "power/charge_limit.hpp"

#include "power/bq25896_registers.hpp"

namespace power {

// uses-cert: stamp GOLD 6DEF-48F2-EA5D-B1D5
platform::PlatformResult<ChargeLimit> ChargeLimit::make(
    core::Current<core::mA> requested)
{
    if (requested < core::Current<core::mA>{0} || requested > kMaxCharge) {
        return std::unexpected(platform::PlatformError::BadArgument);
    }
    return ChargeLimit{static_cast<std::uint8_t>(
        requested.value() / kIchgStep.value())};
}

// uses-cert: stamp GOLD 899A-8B8A-7ABF-0CE3
ChargerByte ChargeLimit::ichgCode() const noexcept
{
    return ChargerByte{code_};
}

// uses-cert: stamp GOLD C1DB-E8F2-2B02-BF02
core::Current<core::mA> ChargeLimit::current() const noexcept
{
    return kIchgStep * code_;
}

}  // namespace power
