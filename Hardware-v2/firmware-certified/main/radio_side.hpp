// uses-cert: stamp-file GOLD D2C8-C64B-D25F-B065
/// @file
/// The radio side of the services: its IDF seams, its records, the first
/// copy of its images to U3 and the stack the start builds.
#pragma once

#include <optional>

#include "boot/analog_view.hpp"
#include "boot_shell/idf_nvs_api.hpp"
#include "composition/late_radio_scan.hpp"
#include "composition/late_tuner_control.hpp"
#include "composition/radio_ports.hpp"
#include "diag_radio/radio_checks.hpp"
#include "radio_shell/eeprom_xtal_record.hpp"
#include "radio_shell/idf_flash_chip_api.hpp"
#include "radio_shell/idf_radio_signals.hpp"
#include "radio_shell/idf_rtos_tick_api.hpp"
#include "radio_shell/image_mirror.hpp"
#include "radio_shell/nvs_af_settings_store.hpp"
#include "radio_shell/nvs_antenna_store.hpp"
#include "radio_shell/nvs_xtal_store.hpp"
#include "radio_shell/radio_stack.hpp"
#include "radio_shell/store_flash_reader.hpp"
#include "radio_shell/u3_image_file.hpp"
#include "fs_wiring.hpp"

namespace firmware {

struct ServicesParts;

/// The records the radio keeps across restarts.
// uses-cert: stamp GOLD 2509-77BF-E680-AAA4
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
};

/// The IDF seams of the radio and the records it keeps.
// uses-cert: stamp GOLD 608A-DE3E-8B84-7ADF
struct RadioSeamParts {
    /// Builds the records over the NVS seam and the EEPROM U1, and the
    /// image file over the files of U3.
    RadioSeamParts(boot_shell::IEspNvsApi& nvs, storage::Eeprom24& eeprom,
                   const storage::IFileReader& files);

    /// Main flash, which holds the image store.
    radio_shell::IdfFlashChipApi flash;
    /// The internal store, read only, the source of the first copy.
    radio_shell::StoreFlashReader internal{flash};
    /// The first copy to U3, run once by the fs task after the mount.
    radio_shell::ImageMirror mirror{internal};
    /// The image file on U3; NotMounted until the volume is mounted.
    radio_shell::U3ImageFile u3;
    /// Ticks of the RTOS.
    radio_shell::IdfRtosTickApi ticks;
    /// Signals of the mailbox.
    radio_shell::IdfRadioSignals signals;
    /// The records.
    RadioStores stores;
};

/// The radio: its seams, the answers the board gives it, the tuner and scan
/// ports the routes are built over, and the stack, built by the start once
/// the NVS and the EEPROM bus are ready.
// uses-cert: stamp GOLD 12FA-9E3E-DB19-F0E3
struct RadioSide {
    /// Builds the seams and the ports, and gives the first copy of the
    /// images to the fs side as its mounted work; the stack is not built.
    RadioSide(const ServicesParts& parts, const boot::IAnalogView& analog,
              FsSide& fs);

    /// The IDF seams and the records.
    RadioSeamParts seams;
    /// The analog state, from the view of the gate.
    composition::RadioAnalogState analog;
    /// The use of the radio until the selector is composed.
    composition::RadioUseBeforeSelector use;
    /// The tuner port of the routes; Unavailable until the stack exists.
    composition::LateTunerControl tuner;
    /// The scan port of the routes; Unavailable until the stack exists.
    composition::LateRadioScan scan;
    /// The checks of the radio and of its images; not built until the start
    /// binds the health of the stack.
    diag::RadioChecks diagnosis;
    /// The radio, from the start on.
    std::optional<radio_shell::RadioStack> stack;
};

}  // namespace firmware
