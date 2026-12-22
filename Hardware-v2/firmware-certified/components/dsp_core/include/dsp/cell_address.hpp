// uses-cert: stamp-file GOLD D61C-1A76-9442-D59E
/// @file
/// Address of one parameter cell of the DSP program. Local to dsp_core, to be
/// moved to the common typed addresses of core once they exist.
#pragma once

#include <cstdint>

namespace dsp {

/// A parameter cell. Not an integer to the rest of the code.
enum class CellAddress : std::uint16_t {};

/// The number the bus sends for the cell.
// uses-cert: stamp GOLD 5315-2516-B90C-BFC0
[[nodiscard]] constexpr std::uint16_t addressOf(CellAddress cell) noexcept
{
    return static_cast<std::uint16_t>(cell);
}

}  // namespace dsp
