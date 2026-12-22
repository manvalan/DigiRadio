// uses-cert: stamp-file GOLD 693E-3F52-5D61-4516
/// @file
/// Conversion of a charge current into the charger code.
#include "power/charge_limit.hpp"

#include "power/bq25896_registers.hpp"

namespace power {

// uses-cert: stamp GOLD 4FE2-8657-D884-4C17
platform::PlatformResult<ChargeLimit> ChargeLimit::make(
    core::Current<core::mA> requested)
{
    if (requested < core::Current<core::mA>{0} || requested > kMaxCharge) {
        return std::unexpected(platform::PlatformError::BadArgument);
    }
    return ChargeLimit{static_cast<std::uint8_t>(
        requested.value() / kIchgStep.value())};
}

// uses-cert: stamp GOLD B584-E1D1-9099-F7B5
ChargerByte ChargeLimit::ichgCode() const noexcept
{
    return ChargerByte{code_};
}

// uses-cert: stamp GOLD 9FBB-2D4B-CF4C-7740
core::Current<core::mA> ChargeLimit::current() const noexcept
{
    return kIchgStep * code_;
}

}  // namespace power
