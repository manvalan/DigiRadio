// uses-cert: stamp-file GOLD 524B-5F53-5043-179C
/// @file
/// The records the radio keeps across restarts, over the NVS seam and the
/// EEPROM U1. Apart from the rest of the radio side so that the host tests
/// compose them as main/ does.
#pragma once

#include "boot_shell/esp_nvs_api.hpp"
#include "radio/varactor_line.hpp"
#include "radio_shell/eeprom_xtal_record.hpp"
#include "radio_shell/nvs_af_settings_store.hpp"
#include "radio_shell/nvs_antenna_store.hpp"
#include "radio_shell/nvs_varactor_store.hpp"
#include "radio_shell/nvs_xtal_store.hpp"
#include "storage/eeprom24.hpp"

namespace firmware {

/// The records the radio keeps across restarts.
// uses-cert: stamp GOLD 4B08-3C1E-86D1-F8E2
struct RadioStores {
    /// Builds the records over the NVS seam and the EEPROM U1.
    RadioStores(boot_shell::IEspNvsApi& nvs, storage::Eeprom24& eeprom);

    /// Record of a crystal calibration.
    radio_shell::NvsXtalStore crystal;
    /// Legacy crystal record of the EEPROM U1, read once.
    radio_shell::EepromXtalRecord legacy;
    /// Settings of the service following.
    radio_shell::NvsAfSettingsStore following;
    /// Antenna capacitors of the stations.
    radio_shell::NvsAntennaCapStore antennas;
    /// Record of the DAB varactor line (fe_dab).
    radio_shell::NvsVaractorStore dabLine;
    /// The DAB varactor line of every boot: the record, else the factory
    /// row.
    radio::VaractorResolver varactor{dabLine};
};

}  // namespace firmware
