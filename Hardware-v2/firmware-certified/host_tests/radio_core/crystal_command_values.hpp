// uses-cert: stamp-file GOLD DEB9-96D5-DF53-CE13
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
