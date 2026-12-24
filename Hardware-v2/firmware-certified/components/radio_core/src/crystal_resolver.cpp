// uses-cert: stamp-file GOLD C753-F358-D5D2-B5C9
/// @file
/// The choice of the crystal values.

#include "radio/crystal_resolver.hpp"

namespace radio {

// uses-cert: stamp GOLD 4877-FC89-1E01-4D75
CrystalResolver::CrystalResolver(const IXtalStore& store,
                                 const ILegacyXtalRecord& legacy) noexcept
    : store_(store), legacy_(legacy)
{
}

// uses-cert: stamp GOLD E613-7F44-A91E-EB84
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
