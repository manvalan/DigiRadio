// uses-cert: stamp-file GOLD ECAA-FE7B-00C9-98B9
/// @file
/// Texts of the diagnostic check of the crystal.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

namespace radio_api {

/// Name of the check.
constexpr char kXtalCheckName[] = "xtal";

/// Names of the origins, in the order of CrystalOrigin.
constexpr auto kXtalOriginNames =
    std::to_array<std::string_view>({"nvs", "eeprom", "default"});

/// Names of the record states, in the order of RecordState.
constexpr auto kXtalStateNames = std::to_array<std::string_view>(
    {"valid", "absent", "corrupt", "unreadable"});

/// Texts before the states of the two records.
constexpr std::string_view kXtalNvsLabel = " nvs=";
constexpr std::string_view kXtalEepromLabel = " u1=";

}  // namespace radio_api
