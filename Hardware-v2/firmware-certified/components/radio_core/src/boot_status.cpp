// uses-cert: stamp-file GOLD A820-284C-B41E-3827
/// @file
/// The gate of the tuners.

#include "radio/boot_status.hpp"

namespace radio {

// uses-cert: stamp GOLD EDEA-94C2-EFFD-354C
RadioStatus requireBooted(const IBootStatus& boot, Band band) noexcept
{
    const BootState state = boot.state();
    if (state.phase() != BootPhase::Booted) {
        return std::unexpected(RadioError::NotBooted);
    }
    if (!state.isBooted(band)) {
        return std::unexpected(RadioError::WrongBand);
    }
    return {};
}

}  // namespace radio
