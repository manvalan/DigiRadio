// uses-cert: stamp-file GOLD 0B29-9527-BDDE-3B7F
/// @file
/// Address of one parameter cell of the DSP program. Local to dsp_core, to be
/// moved to the common typed addresses of core once they exist.
#pragma once

#include <cstdint>

namespace dsp {

/// A parameter cell. Not an integer to the rest of the code.
enum class CellAddress : std::uint16_t {};

/// The number the bus sends for the cell.
// uses-cert: stamp GOLD F5F9-E96E-D58F-ADC9
[[nodiscard]] constexpr std::uint16_t addressOf(CellAddress cell) noexcept
{
    return static_cast<std::uint16_t>(cell);
}

}  // namespace dsp
