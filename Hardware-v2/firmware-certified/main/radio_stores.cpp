// uses-cert: stamp-file GOLD 034B-0F41-7DB0-C936
/// @file
/// The records of the radio over the production NVS and the EEPROM U1.
#include "radio_stores.hpp"

namespace firmware {

/// The records read and write the production NVS and the EEPROM U1.
// uses-cert: stamp GOLD 64EF-54CB-837E-97FD
RadioStores::RadioStores(boot_shell::IEspNvsApi& nvs,
                         storage::Eeprom24& eeprom)
    : crystal(nvs),
      legacy(eeprom),
      following(nvs),
      antennas(nvs),
      dabLine(nvs)
{
}

}  // namespace firmware
