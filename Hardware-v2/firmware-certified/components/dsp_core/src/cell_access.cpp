// uses-cert: stamp-file GOLD EF9B-8B4D-2777-654C
/// @file
/// Carries out the accesses to single cells.

#include "dsp/cell_access.hpp"

#include <algorithm>

#include "dsp/cell_read.hpp"
#include "dsp/dsp_image_constants.hpp"

namespace dsp {

namespace {

/// True when the zone holds the address.
// uses-cert: stamp GOLD 826C-32C3-29D7-8DC4
bool holds(const ImageZone& zone, std::int64_t number)
{
    return number >= zone.first && number < zone.end;
}

}  // namespace

// uses-cert: stamp GOLD 0033-C6AE-4A57-415F
std::optional<CellAddress> parameterCell(std::int64_t number)
{
    if (!holds(kImageZones[0], number) && !holds(kImageZones[1], number)) {
        return std::nullopt;
    }
    return CellAddress{static_cast<std::uint16_t>(number)};
}

// uses-cert: stamp GOLD 9BDE-C759-8015-8648
std::expected<void, DspError> CellAccess::run(const CellCommand& command)
{
    if (const auto* write = std::get_if<WriteCell>(&command)) {
        return writer_.writeWord(
            addressOf(write->cell), write->word.value());
    }
    const ReadCell& read = *std::get_if<ReadCell>(&command);
    return readCellWord(bus_, addressOf(read.cell))
        .transform([&read](std::int32_t word) {
            read.into->keep(ParamWord{word});
        });
}

}  // namespace dsp
