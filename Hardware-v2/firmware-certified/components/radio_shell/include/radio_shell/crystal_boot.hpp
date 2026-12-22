// uses-cert: stamp-file GOLD 3EE9-3CCE-5BC7-8A51
/// @file
/// The crystal values the radio starts with on this board.
#pragma once

#include "radio/crystal_resolver.hpp"
#include "radio/xtal_stores.hpp"
#include "storage/eeprom24.hpp"

namespace radio_shell {

/// Reads the NVS record, then the legacy record of U1, and picks the values;
/// the factory ones when neither is usable. It only reads.
[[nodiscard]] radio::ResolvedCrystal resolveCrystal(
    const radio::IXtalStore& store, storage::Eeprom24& eeprom);

/// The same when the bus of the EEPROM cannot be opened: U1 is Unreadable.
[[nodiscard]] radio::ResolvedCrystal resolveCrystal(
    const radio::IXtalStore& store);

}  // namespace radio_shell
