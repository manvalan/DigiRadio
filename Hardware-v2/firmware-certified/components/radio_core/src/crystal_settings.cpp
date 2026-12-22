// uses-cert: stamp-file GOLD 1D3D-00ED-7526-8C3F
/// @file
/// The crystal values in use.

#include "radio/crystal_settings.hpp"

namespace radio {

// uses-cert: stamp GOLD DB81-6F68-1B6D-4BD4
CrystalSettings::CrystalSettings(const ResolvedCrystal& resolved) noexcept
    : current_(resolved)
{
}

// uses-cert: stamp GOLD 54E3-67B0-99B6-FEC9
PowerUpParams CrystalSettings::powerUp() const noexcept
{
    const std::lock_guard lock(mutex_);
    return current_.params;
}

// uses-cert: stamp GOLD A9C4-2E37-8E20-8418
ResolvedCrystal CrystalSettings::current() const noexcept
{
    const std::lock_guard lock(mutex_);
    return current_;
}

// uses-cert: stamp GOLD 7124-1D20-520E-3DC7
void CrystalSettings::tryOut(const PowerUpParams& params) noexcept
{
    const std::lock_guard lock(mutex_);
    current_.params = params;
}

// uses-cert: stamp GOLD 8346-6720-15DE-2C01
void CrystalSettings::adopt(const PowerUpParams& params) noexcept
{
    const std::lock_guard lock(mutex_);
    current_.params = params;
    current_.origin = CrystalOrigin::Nvs;
    current_.nvs = RecordState::Valid;
}

// uses-cert: stamp GOLD 171E-0E92-0B5A-1000
void CrystalSettings::restore(const ResolvedCrystal& previous) noexcept
{
    const std::lock_guard lock(mutex_);
    current_ = previous;
}

}  // namespace radio
