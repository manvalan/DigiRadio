// uses-cert: stamp-file GOLD 87EF-70A0-0E72-B0AB
/// @file
/// The return of the crystal to the values without the NVS record.
#pragma once

#include <expected>

#include "radio/crystal_resolver.hpp"
#include "radio/crystal_settings.hpp"
#include "radio/xtal_error.hpp"
#include "radio/xtal_stores.hpp"

namespace radio {

/// Erases the NVS record and puts the fallback in use: the EEPROM record
/// when it was valid at the start, else the factory values. It reaches no
/// EEPROM and no chip; the values count from the next boot of the chip.
// uses-cert: stamp GOLD E87F-1A61-A62E-C00B
class CrystalFactory {
public:
    /// The settings and the store must outlive the factory.
    CrystalFactory(CrystalSettings& settings, IXtalStore& store,
                   const ResolvedCrystal& fallback) noexcept;

    /// The values in use now. SaveFailed, with nothing changed, when the
    /// record could not be erased.
    [[nodiscard]] std::expected<ResolvedCrystal, XtalError> run();

private:
    CrystalSettings& settings_;
    IXtalStore& store_;
    ResolvedCrystal fallback_;
};

}  // namespace radio
