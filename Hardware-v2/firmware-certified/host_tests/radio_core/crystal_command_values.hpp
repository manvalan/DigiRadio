// uses-cert: stamp-file GOLD 03BF-D28E-072D-2F1A
/// @file
/// The typed crystal values behind the expected POWER_UP bytes.
#pragma once

#include "radio/crystal_types.hpp"
#include "radio_test_constants.hpp"

namespace radio_test {

/// The crystal values of the POWER_UP byte test.
constexpr radio::PowerUpParams kCommandParams{
    radio::CrystalBias::fixed(kIbias),
    radio::CrystalFrequency::fixed(core::Frequency<core::Hz>(kXtalHz)),
    radio::CrystalTrim::fixed(kCtun)};

}  // namespace radio_test
