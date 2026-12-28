// uses-cert: stamp-file GOLD C652-9009-5CB1-FC54
/// @file
/// The choice of the crystal values.

#include "radio/crystal_resolver.hpp"

namespace radio {

// uses-cert: stamp GOLD 66CF-FB68-3F70-0786
CrystalResolver::CrystalResolver(const IXtalStore& store,
                                 const ILegacyXtalRecord& legacy) noexcept
    : store_(store), legacy_(legacy)
{
}

// uses-cert: stamp GOLD BA2D-86DA-A437-9BE8
ResolvedCrystal CrystalResolver::resolve() const noexcept
{
    ResolvedCrystal chosen = fallback();
    const RecordRead nvs = store_.read();
    chosen.nvs = nvs.state();
    if (const auto stored = nvs.params()) {
        chosen.params = *stored;
        chosen.origin = CrystalOrigin::Nvs;
    }
    return chosen;
}

// uses-cert: stamp GOLD 175A-1C23-B398-D43B
ResolvedCrystal CrystalResolver::fallback() const noexcept
{
    const RecordRead eeprom = legacy_.read();
    ResolvedCrystal chosen{kDefaultPowerUp, CrystalOrigin::Default,
                           RecordState::Absent, eeprom.state()};
    if (const auto legacy = eeprom.params()) {
        chosen.params = *legacy;
        chosen.origin = CrystalOrigin::Eeprom;
    }
    return chosen;
}

}  // namespace radio
