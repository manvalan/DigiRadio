// uses-cert: stamp-file GOLD 16E7-993D-32F9-F0A2
/// @file
/// Names of the members and values of the "xtal" object. They are short.
#pragma once

#include <array>
#include <string_view>

namespace radio_health {

/// Name of the part of "radio_extra" that holds the crystal.
constexpr char kXtalField[] = "xtal";

/// Member with the frequency in use, in hertz.
constexpr char kHzField[] = "hz";

/// Member with the bias of the oscillator.
constexpr char kIbiasField[] = "ibias";

/// Member with the trim.
constexpr char kCtunField[] = "ctun";

/// Member with the origin of the values.
constexpr char kOriginField[] = "origin";

/// Member with the state of the NVS record.
constexpr char kNvsField[] = "nvs";

/// Member with the state of the EEPROM record.
constexpr char kEepromField[] = "eeprom";

/// Names of the origins, in the order of CrystalOrigin.
constexpr auto kOriginNames =
    std::to_array<std::string_view>({"nvs", "eeprom", "default"});

/// Names of the record states, in the order of RecordState.
constexpr auto kRecordStateNames = std::to_array<std::string_view>(
    {"valid", "absent", "corrupt", "unreadable"});

}  // namespace radio_health
