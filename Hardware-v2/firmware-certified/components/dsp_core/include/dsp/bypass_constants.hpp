// uses-cert: stamp-file GOLD D555-DDBB-7E1C-A660
/// @file
/// Words of the section switches of program v6. Values only: no function
/// lives here.
#pragma once

#include "dsp/param_word.hpp"

namespace dsp::mixer {

/// Word that leaves a section out: a whole number, not 8.24.
constexpr ParamWord kSectionLeftOut{0};

/// Word that puts a section in the signal.
constexpr ParamWord kSectionIn{1};

}  // namespace dsp::mixer
