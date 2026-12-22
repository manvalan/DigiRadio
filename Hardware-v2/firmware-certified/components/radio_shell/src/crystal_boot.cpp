// uses-cert: stamp-file GOLD B0AE-3B81-E886-FDCC
/// @file
/// The choice of the crystal values at start.

#include "radio_shell/crystal_boot.hpp"

#include "radio_shell/eeprom_xtal_record.hpp"

namespace radio_shell {

namespace {

/// The record of an EEPROM that cannot be reached.
// uses-cert: stamp GOLD D6A9-85C3-644D-B5BC
class UnreachableXtalRecord final : public radio::ILegacyXtalRecord {
public:
    /// Always Unreadable.
    // uses-cert: stamp GOLD F78B-F998-80BB-0503
    [[nodiscard]] radio::RecordRead read() const noexcept override
    {
        return radio::RecordRead::failed(radio::RecordState::Unreadable);
    }
};

}  // namespace

// uses-cert: stamp GOLD DABD-911E-89C6-DC8D
radio::ResolvedCrystal resolveCrystal(const radio::IXtalStore& store,
                                      storage::Eeprom24& eeprom)
{
    const EepromXtalRecord legacy(eeprom);
    return radio::CrystalResolver(store, legacy).resolve();
}

// uses-cert: stamp GOLD B1BF-7A88-1628-AE4C
radio::ResolvedCrystal resolveCrystal(const radio::IXtalStore& store)
{
    const UnreachableXtalRecord legacy;
    return radio::CrystalResolver(store, legacy).resolve();
}

}  // namespace radio_shell
