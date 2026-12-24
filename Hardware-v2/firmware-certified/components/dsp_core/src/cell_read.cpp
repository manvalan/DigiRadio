// uses-cert: stamp-file GOLD B89F-B02C-4DE3-F8B7
/// @file
/// Query of one parameter cell of the chip.

#include "dsp/cell_read.hpp"

#include <array>

#include "dsp/safeload.hpp"

namespace dsp {

// uses-cert: stamp GOLD 41EF-CDB1-9201-B55C
std::expected<std::int32_t, DspError> readCellWord(
    IAdauBus& bus, std::uint16_t cell)
{
    std::array<std::uint8_t, kCellBytes> bytes{};
    return bus.read(cell, bytes).transform(
        [&bytes] { return cellValue(bytes); });
}

}  // namespace dsp
