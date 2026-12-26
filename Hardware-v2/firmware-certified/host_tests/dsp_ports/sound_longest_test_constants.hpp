// uses-cert: stamp-file GOLD 5710-5655-FC66-E873
/// @file
/// Command times given to the health part of the sound. Values only.
#pragma once

#include "core/quantity.hpp"
#include "core/units.hpp"

namespace dsp_ports::test {

constexpr core::Delay<core::ms> kCurveTook{177};
constexpr core::Delay<core::ms> kSceneTook{634};
constexpr core::Delay<core::ms> kRouteTook{366};
constexpr core::Delay<core::ms> kVolumeTook{12};
constexpr core::Delay<core::ms> kCorrectionTook{123};

/// Longer than any command may take: five digits.
constexpr core::Delay<core::ms> kHugeTook{99999};

}  // namespace dsp_ports::test
