// uses-cert: stamp-file GOLD C049-5188-BF2F-7633
/// @file
/// Names of the members and values of the "radio" object.
#pragma once

#include <array>
#include <string_view>

namespace radio_health {

/// Name of the section, the member of the health card.
constexpr char kRadioSectionName[] = "radio";

/// Name of the group of the radio health that the radio object has no room
/// for: the parts "store", "xtal" and "slides".
constexpr char kRadioExtraGroupName[] = "radio_extra";

/// Member that tells whether the analog side is powered.
constexpr char kAnalogField[] = "analog";

/// Member with the band of the last boot.
constexpr char kBandField[] = "band";

/// Member that tells whether the chip runs its firmware.
constexpr char kBootedField[] = "booted";

/// Member with the duration of the boot, in milliseconds.
constexpr char kBootMsField[] = "boot_ms";

/// Names of the bands: "none", then one for each Band, in order.
constexpr auto kBandNames =
    std::to_array<std::string_view>({"none", "fm", "dab"});

/// Member with the received signal strength, in dBuV.
constexpr char kRssiField[] = "rssi";

/// Member with the signal to noise ratio, in dB.
constexpr char kSnrField[] = "snr";

/// Member with the tuned FM frequency, in kHz.
constexpr char kFreqKhzField[] = "freq_khz";

/// Member with the carrier to noise ratio, in dB.
constexpr char kCnrField[] = "cnr";

/// Member with the quality of the Fast Information Channel.
constexpr char kFicQualityField[] = "fic_quality";

/// Member with the FIC blocks that failed their check.
constexpr char kFicErrorsField[] = "fic_err";

/// Member with the name of the tuned DAB channel.
constexpr char kChannelField[] = "channel";

/// Member with the name of the last failure; absent when nothing failed.
constexpr char kErrorField[] = "error";

}  // namespace radio_health
