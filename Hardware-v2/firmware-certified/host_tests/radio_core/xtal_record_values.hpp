// uses-cert: stamp-file GOLD CC3B-3AAE-96BC-CC79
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
