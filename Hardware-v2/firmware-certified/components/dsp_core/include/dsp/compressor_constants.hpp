// uses-cert: stamp-file GOLD 209A-A2F6-BC01-60E6
/// @file
/// The tables of the four-band compressor. Values only: no function lives
/// here.
#pragma once

#include <array>

#include "dsp/cell_map_v6_compressor_constants.hpp"

namespace dsp {

/// Words of one compressor table.
using CurveWords = std::array<ParamWord, v6::kCompressorCurveV1.size()>;

/// One table of the chip and what the export ships in it.
// uses-cert: stamp GOLD 9ADF-607F-B8B1-81C4
struct CompressorTable {
    /// First cell.
    CellAddress first;
    /// Flat words of the export.
    const CurveWords& shipped;
};

/// The four bands of the left channel, then those of the right one.
constexpr std::array<CompressorTable, 8> kCompressorTables{{
    {v6::kCellCompressorLeftBand0, v6::kShippedCompressorLeftBand0},
    {v6::kCellCompressorLeftBand1, v6::kShippedCompressorLeftBand1},
    {v6::kCellCompressorLeftBand2, v6::kShippedCompressorLeftBand2},
    {v6::kCellCompressorLeftBand3, v6::kShippedCompressorLeftBand3},
    {v6::kCellCompressorRightBand0, v6::kShippedCompressorRightBand0},
    {v6::kCellCompressorRightBand1, v6::kShippedCompressorRightBand1},
    {v6::kCellCompressorRightBand2, v6::kShippedCompressorRightBand2},
    {v6::kCellCompressorRightBand3, v6::kShippedCompressorRightBand3},
}};

}  // namespace dsp
