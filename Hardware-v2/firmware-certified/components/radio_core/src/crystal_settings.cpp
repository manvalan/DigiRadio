// uses-cert: stamp-file GOLD 2948-C2CE-9630-97D2
/// @file
/// The crystal values in use.

#include "radio/crystal_settings.hpp"

namespace radio {

// uses-cert: stamp GOLD 04BD-E20E-E205-3F9A
CrystalSettings::CrystalSettings(const ResolvedCrystal& resolved) noexcept
    : current_(resolved)
{
}

// uses-cert: stamp GOLD 91A2-C083-46F1-29C1
PowerUpParams CrystalSettings::powerUp() const noexcept
{
    const std::lock_guard lock(mutex_);
    return current_.params;
}

// uses-cert: stamp GOLD 0A9F-D392-EAD4-9E83
ResolvedCrystal CrystalSettings::current() const noexcept
{
    const std::lock_guard lock(mutex_);
    return current_;
}

// uses-cert: stamp GOLD 852F-F3A0-13C7-7EA1
void CrystalSettings::tryOut(const PowerUpParams& params) noexcept
{
    const std::lock_guard lock(mutex_);
    current_.params = params;
}

// uses-cert: stamp GOLD 9075-2319-6B1E-D140
void CrystalSettings::adopt(const PowerUpParams& params) noexcept
{
    const std::lock_guard lock(mutex_);
    current_.params = params;
    current_.origin = CrystalOrigin::Nvs;
    current_.nvs = RecordState::Valid;
}

// uses-cert: stamp GOLD 4C8F-7E0C-7F64-2056
void CrystalSettings::restore(const ResolvedCrystal& previous) noexcept
{
    const std::lock_guard lock(mutex_);
    current_ = previous;
}

}  // namespace radio
