// uses-cert: stamp-file GOLD F262-3634-9A8D-AA78
/// @file
/// Values of the tests of the single cell access.
#pragma once

#include "dsp/cell_command.hpp"

namespace dsp::test {

/// A bass enhancer cell, in DM1.
constexpr dsp::CellAddress kDiagCell{24802};

/// A word with its sign bit set.
constexpr dsp::ParamWord kDiagWord{-16777216};

}  // namespace dsp::test
