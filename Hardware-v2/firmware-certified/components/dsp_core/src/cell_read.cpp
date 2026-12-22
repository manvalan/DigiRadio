// uses-cert: stamp-file GOLD CAD2-4FC9-742D-5143
/// @file
/// Query of one parameter cell of the chip.

#include "dsp/cell_read.hpp"

#include <array>

#include "dsp/safeload.hpp"

namespace dsp {

// uses-cert: stamp GOLD FD2A-B201-2B3A-8F2E
std::expected<std::int32_t, DspError> readCellWord(
    IAdauBus& bus, std::uint16_t cell)
{
    std::array<std::uint8_t, kCellBytes> bytes{};
    return bus.read(cell, bytes).transform(
        [&bytes] { return cellValue(bytes); });
}

}  // namespace dsp
