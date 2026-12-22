// uses-cert: stamp-file GOLD 122E-1167-89AE-7E78
/// @file
/// The gate of the tuners.

#include "radio/boot_status.hpp"

namespace radio {

// uses-cert: stamp GOLD CC9F-2F76-636C-CB15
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
