// uses-cert: stamp-file GOLD 297B-D9B7-4F7A-5A89
/// @file
/// The typed crystal values that the boot rigs give the loader.
#pragma once

#include "boot_test_constants.hpp"
#include "radio/crystal_types.hpp"

namespace radio_test {

/// The crystal values of the boot tests.
constexpr radio::PowerUpParams kBootParams{
    radio::CrystalBias::fixed(kBootIbias),
    radio::CrystalFrequency::fixed(
        core::Frequency<core::Hz>(kBootXtalHz)),
    radio::CrystalTrim::fixed(kBootCtun)};

}  // namespace radio_test
