// uses-cert: stamp-file GOLD AD15-9B15-F03F-BF94
/// @file
/// Where the boot of the chip stands.

#include "radio/boot_state.hpp"

namespace radio {

// uses-cert: stamp GOLD E06D-ECE7-3E97-9111
BootState::BootState(BootPhase phase, Band band, RadioError error) noexcept
    : phase_(phase), band_(band), error_(error)
{
}

// uses-cert: stamp GOLD 5F36-26E2-3E4C-15E5
BootState BootState::booting() noexcept
{
    return {BootPhase::Booting, Band::Fm, RadioError::NotBooted};
}

// uses-cert: stamp GOLD 3859-B71F-BCBD-D50F
BootState BootState::booted(Band band) noexcept
{
    return {BootPhase::Booted, band, RadioError::NotBooted};
}

// uses-cert: stamp GOLD 89BD-5004-32A8-DBF9
BootState BootState::failed(RadioError error) noexcept
{
    return {BootPhase::Failed, Band::Fm, error};
}

// uses-cert: stamp GOLD A00E-4B8C-9260-25C1
BootPhase BootState::phase() const noexcept
{
    return phase_;
}

// uses-cert: stamp GOLD D82E-6F66-BAAF-9A2F
bool BootState::isBooted(Band band) const noexcept
{
    return phase_ == BootPhase::Booted && band_ == band;
}

// uses-cert: stamp GOLD 2F0A-DE66-D80E-4E9D
std::optional<RadioError> BootState::error() const noexcept
{
    if (phase_ != BootPhase::Failed) {
        return std::nullopt;
    }
    return error_;
}

}  // namespace radio
