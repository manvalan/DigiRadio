// uses-cert: stamp-file GOLD D137-7868-F55C-8A39
/// @file
/// Replacement of the start word of parameter cells in the program image.

#include "dsp/cell_override.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>

#include "dsp/dsp_constants.hpp"
#include "dsp/safeload.hpp"

namespace dsp {

namespace {

/// Byte offset of the cell in a write of `size` bytes that starts at
/// `first`; nothing when the write does not reach it.
// uses-cert: stamp GOLD 0BF4-72DF-74CF-B87A
std::optional<std::size_t> cellOffset(
    std::uint16_t first, std::size_t size, std::uint16_t cell)
{
    if (cell < first) {
        return std::nullopt;
    }
    const std::size_t offset = (cell - first) * kMemoryWordBytes;
    if (offset + kCellBytes > size) {
        return std::nullopt;
    }
    return offset;
}

/// True when some write of the image reaches the cell.
// uses-cert: stamp GOLD 68CE-933E-C70C-A342
bool imageSets(const ProgramImage& image, std::uint16_t cell)
{
    return std::ranges::any_of(image.records(), [cell](const auto& record) {
        return record.kind == RecordKind::Write
            && cellOffset(record.address, record.data.size(), cell)
                   .has_value();
    });
}

}  // namespace

// uses-cert: stamp GOLD 9382-9178-E647-9353
void applyCellOverride(std::span<std::uint8_t> block, std::uint16_t first,
    const CellOverride& replacement)
{
    const auto bytes = cellBytes(replacement.word.value());
    for (const std::uint16_t cell :
         {replacement.cells.left, replacement.cells.right}) {
        const auto offset = cellOffset(first, block.size(), cell);
        if (offset) {
            std::ranges::copy(bytes, block.subspan(*offset).begin());
        }
    }
}

// uses-cert: stamp GOLD 1CE6-3A25-A86E-8357
std::expected<void, DspError> checkImageSetsCells(
    const ProgramImage& image, const StereoCells& cells)
{
    if (!imageSets(image, cells.left) || !imageSets(image, cells.right)) {
        return std::unexpected(DspError::BadImage);
    }
    return {};
}

}  // namespace dsp
