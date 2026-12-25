// uses-cert: stamp-file GOLD C722-3A2F-6028-4099
/// @file
/// Numbers of the tests of the v6 sound routes.
#pragma once

#include <array>

#include "dsp/imported_biquad.hpp"

namespace api_test {

/// A stage with numbers that six digits would not keep.
constexpr dsp::ImportedBiquad kFineStage{
    0.9871234567890123, -1.9731234567890123, 0.9862000000000001,
    -1.9731987654321098, 0.9734123456789012};

}  // namespace api_test
