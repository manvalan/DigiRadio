// uses-cert: stamp-file GOLD B469-89FD-3E7B-C15A
/// @file
/// Tune commands of the tests of the last tune.
#pragma once

#include "dab_test_constants.hpp"
#include "radio/radio_command.hpp"
#include "scan_test_constants.hpp"

namespace radio_test {

/// A tune of the low station, with the capacitor chosen by the chip.
// uses-cert: stamp GOLD 441B-958A-725A-69BD
inline radio::command::TuneFm automaticFmTune()
{
    const auto frequency = radio::FmFrequency::make(
        core::Frequency<core::kHz>{kLowStationKhz});
    return {*frequency, radio::TuneOrigin::Person};
}

/// A tune of a DAB channel with a forced capacitor.
// uses-cert: stamp GOLD 8C44-5342-C74A-79A3
inline radio::command::TuneDab forcedDabTune()
{
    return {*radio::DabChannel::fromIndex(kLastIndex),
            radio::TuneOrigin::Person,
            *radio::AntennaCapacitor::make(kDabForcedAntCap)};
}

}  // namespace radio_test
