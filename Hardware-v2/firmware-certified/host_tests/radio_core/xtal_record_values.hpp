// uses-cert: stamp-file GOLD 6804-3ED7-62CF-4D01
/// @file
/// The typed values of the record tests.
#pragma once

#include "radio/crystal_types.hpp"
#include "xtal_test_constants.hpp"

namespace radio_test {

/// The calibrated values of the record tests.
constexpr radio::PowerUpParams kRecordParams{
    radio::CrystalBias::fixed(kRecordBias),
    radio::CrystalFrequency::fixed(
        core::Frequency<core::Hz>(kRecordHertz)),
    radio::CrystalTrim::fixed(kRecordTrim)};

}  // namespace radio_test
