// uses-cert: stamp-file GOLD 02E8-DC9F-66D2-580F
/// @file
/// The tables of the four-band compressor. Values only: no function lives
/// here.
#pragma once

#include <array>

#include "dsp/cell_map_compressor_constants.hpp"

namespace dsp {

/// Words of one compressor table.
using CurveWords = std::array<ParamWord, kCompressorCurveV1.size()>;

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
    {kCellCompressorLeftBand0, kShippedCompressorLeftBand0},
    {kCellCompressorLeftBand1, kShippedCompressorLeftBand1},
    {kCellCompressorLeftBand2, kShippedCompressorLeftBand2},
    {kCellCompressorLeftBand3, kShippedCompressorLeftBand3},
    {kCellCompressorRightBand0, kShippedCompressorRightBand0},
    {kCellCompressorRightBand1, kShippedCompressorRightBand1},
    {kCellCompressorRightBand2, kShippedCompressorRightBand2},
    {kCellCompressorRightBand3, kShippedCompressorRightBand3},
}};

}  // namespace dsp
