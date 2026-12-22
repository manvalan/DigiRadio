// uses-cert: stamp-file GOLD 0558-7E6A-913E-0BC8
/// @file
/// Values of the tests of the "xtal" member.
#pragma once

#include "../radio_core/xtal_record_values.hpp"
#include "radio/radio_health.hpp"

namespace radio_health_test {

/// A crystal from the EEPROM with a damaged NVS record.
constexpr radio::ResolvedCrystal kEepromCrystal{
    radio_test::kRecordParams, radio::CrystalOrigin::Eeprom,
    radio::RecordState::Corrupt, radio::RecordState::Valid};

/// Its member.
constexpr char kEepromJson[] =
    R"({"hz":19199750,"ibias":80,"ctun":3,"origin":"eeprom",)"
    R"("nvs":"corrupt","eeprom":"valid"})";

/// A crystal with the longest names.
constexpr radio::ResolvedCrystal kBrokenCrystal{
    radio::kDefaultPowerUp, radio::CrystalOrigin::Default,
    radio::RecordState::Unreadable, radio::RecordState::Unreadable};

/// A booted DAB chip that took long to boot.
constexpr radio::RadioBoot kLongestBoot{radio::Band::Dab,
                                        radio::ChipRun::NotBooted,
                                        core::Delay<core::ms>{UINT32_MAX}};

}  // namespace radio_health_test
