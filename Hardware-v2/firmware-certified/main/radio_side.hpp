// uses-cert: stamp-file GOLD D85D-6A3B-B0EA-DB19
/// @file
/// The radio side of the services: its IDF seams, its records, the first
/// copy of its images to U3 and the stack the start builds.
#pragma once

#include <optional>

#include "boot/analog_view.hpp"
#include "boot/update_power.hpp"
#include "boot_shell/idf_nvs_api.hpp"
#include "composition/late_antenna_curve.hpp"
#include "composition/late_crystal_job.hpp"
#include "composition/late_radio_scan.hpp"
#include "composition/late_signal_meter.hpp"
#include "composition/late_tuner_control.hpp"
#include "composition/radio_ports.hpp"
#include "diag_radio/radio_checks.hpp"
#include "radio_health/mirrored_health.hpp"
#include "radio_shell/eeprom_xtal_record.hpp"
#include "radio_shell/idf_flash_chip_api.hpp"
#include "radio_shell/idf_radio_signals.hpp"
#include "radio_shell/idf_rtos_tick_api.hpp"
#include "radio_shell/image_mirror.hpp"
#include "radio_shell/nvs_af_settings_store.hpp"
#include "radio_shell/nvs_antenna_store.hpp"
#include "radio_shell/nvs_varactor_store.hpp"
#include "radio_shell/nvs_xtal_store.hpp"
#include "radio_shell/radio_stack.hpp"
#include "radio_shell/store_flash_reader.hpp"
#include "radio_shell/u3_image_file.hpp"
#include "fs_wiring.hpp"

namespace firmware {

struct ServicesParts;
struct ServicesViews;

/// The records the radio keeps across restarts.
// uses-cert: stamp GOLD B90D-4D0A-DBB9-3BB5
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

/// What the files of U3 and the power give the images of the radio.
// uses-cert: stamp GOLD A3F2-B053-647F-4C41
struct RadioImageSources {
    /// The files of U3; NotMounted until the volume is mounted.
    const storage::IFileReader& files;
    /// Whether the battery lets the board write.
    const boot::IUpdatePower& power;
};

/// The images of the radio beyond the internal store: the file on U3, its
/// first copy and the health that tells what the copy did.
// uses-cert: stamp GOLD 3885-BF6F-DE59-09C4
struct RadioImageParts {
    /// Builds the copy over the internal store and the file over U3.
    RadioImageParts(const radio_shell::IFlashChipApi& flash,
                    const RadioImageSources& sources);

    /// The internal store, read only, the source of the first copy.
    radio_shell::StoreFlashReader internal;
    /// The first copy to U3, run once by the fs task after the mount; the
    /// only one, registered as the mounted work of the fs side.
    radio_shell::ImageMirror mirror;
    /// The image file on U3; NotMounted until the volume is mounted.
    radio_shell::U3ImageFile u3;
    /// The health of the radio with the outcome of the copy.
    radio_health::MirroredHealth health{mirror};
};

/// The IDF seams of the radio and the records it keeps.
// uses-cert: stamp GOLD 12CA-8FAD-FA3B-7DFF
struct RadioSeamParts {
    /// Builds the records over the NVS seam and the EEPROM U1, and the
    /// images over the files of U3 and the power.
    RadioSeamParts(boot_shell::IEspNvsApi& nvs, storage::Eeprom24& eeprom,
                   const RadioImageSources& sources);

    /// Main flash, which holds the image store.
    radio_shell::IdfFlashChipApi flash;
    /// The file on U3, its first copy and the health of the copy.
    RadioImageParts images;
    /// Ticks of the RTOS.
    radio_shell::IdfRtosTickApi ticks;
    /// Signals of the mailbox.
    radio_shell::IdfRadioSignals signals;
    /// The records.
    RadioStores stores;
};

/// The ports the routes are built over before the start builds the radio;
/// each answers Unavailable until the start attaches the stack to it.
// uses-cert: stamp GOLD 59D7-409D-DA10-10C9
struct RadioLatePorts {
    /// The tuner.
    composition::LateTunerControl tuner;
    /// The scans.
    composition::LateRadioScan scan;
    /// The quality of the signal.
    composition::LateSignalMeter signal;
    /// The curve of the DAB antenna.
    composition::LateAntennaCurve curve;
    /// The crystal job.
    composition::LateCrystalJob crystal;
};

/// The radio: its seams, the answers the board gives it, the tuner and scan
/// ports the routes are built over, and the stack, built by the start once
/// the NVS and the EEPROM bus are ready.
// uses-cert: stamp GOLD ABA8-254E-9CEA-0C68
struct RadioSide {
    /// Builds the seams and the ports, and gives the first copy of the
    /// images to the fs side as its mounted work; the stack is not built.
    RadioSide(const ServicesParts& parts, const ServicesViews& views,
              FsSide& fs);

    /// The IDF seams and the records.
    RadioSeamParts seams;
    /// The analog state, from the view of the gate.
    composition::RadioAnalogState analog;
    /// The use of the radio until the selector is composed.
    composition::RadioUseBeforeSelector use;
    /// The ports of the routes; Unavailable until the stack exists.
    RadioLatePorts late;
    /// The checks of the radio and of its images; not built until the start
    /// binds the health of the stack.
    diag::RadioChecks diagnosis;
    /// The radio, from the start on.
    std::optional<radio_shell::RadioStack> stack;
};

}  // namespace firmware
