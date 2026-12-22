// uses-cert: stamp-file GOLD 08C7-4A0C-252F-3938
/// @file
/// The choice of the crystal values.

#include "radio/crystal_resolver.hpp"

namespace radio {

// uses-cert: stamp GOLD F49F-FAEE-FE1D-DBE6
CrystalResolver::CrystalResolver(const IXtalStore& store,
                                 const ILegacyXtalRecord& legacy) noexcept
    : store_(store), legacy_(legacy)
{
}

// uses-cert: stamp GOLD 64B2-B314-78D6-A3B0
ResolvedCrystal CrystalResolver::resolve() const noexcept
{
    const RecordRead nvs = store_.read();
    const RecordRead eeprom = legacy_.read();
    ResolvedCrystal chosen{kDefaultPowerUp, CrystalOrigin::Default,
                           nvs.state(), eeprom.state()};
    if (const auto stored = nvs.params()) {
        chosen.params = *stored;
        chosen.origin = CrystalOrigin::Nvs;
    } else if (const auto legacy = eeprom.params()) {
        chosen.params = *legacy;
        chosen.origin = CrystalOrigin::Eeprom;
    }
    return chosen;
}

}  // namespace radio
