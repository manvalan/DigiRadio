// uses-cert: stamp-file GOLD 4B0C-1A90-92D6-FC5B
/// @file
/// Where the boot of the chip stands.

#include "radio/boot_state.hpp"

namespace radio {

// uses-cert: stamp GOLD A151-3334-3C6D-E2BD
BootState::BootState(BootPhase phase, Band band, RadioError error) noexcept
    : phase_(phase), band_(band), error_(error)
{
}

// uses-cert: stamp GOLD 5816-A01C-05E6-2A53
BootState BootState::booting() noexcept
{
    return {BootPhase::Booting, Band::Fm, RadioError::NotBooted};
}

// uses-cert: stamp GOLD E711-61C7-2423-7A79
BootState BootState::booted(Band band) noexcept
{
    return {BootPhase::Booted, band, RadioError::NotBooted};
}

// uses-cert: stamp GOLD 68CD-CC89-E41F-EC8D
BootState BootState::failed(RadioError error) noexcept
{
    return {BootPhase::Failed, Band::Fm, error};
}

// uses-cert: stamp GOLD C0FC-2FFF-8E28-5A6E
BootPhase BootState::phase() const noexcept
{
    return phase_;
}

// uses-cert: stamp GOLD 7BB4-7E72-B0CD-5207
bool BootState::isBooted(Band band) const noexcept
{
    return phase_ == BootPhase::Booted && band_ == band;
}

// uses-cert: stamp GOLD 7792-D086-B1C2-B804
std::optional<RadioError> BootState::error() const noexcept
{
    if (phase_ != BootPhase::Failed) {
        return std::nullopt;
    }
    return error_;
}

}  // namespace radio
