// uses-cert: stamp-file GOLD 2F9B-355D-43A1-683D
/// @file
/// Turns the writes seen by the fake bus back into safeloaded cells.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "dsp_test_constants.hpp"
#include "fakes.hpp"

namespace dsp::test {

/// One cell loaded by a one-word safeload.
// uses-cert: stamp GOLD 8DFB-5666-6036-9010
struct Loaded {
    /// Target cell.
    std::uint16_t cell;
    /// Word it received.
    std::int32_t word;
    /// Field by field comparison.
    bool operator==(const Loaded&) const = default;
};

/// Value of a big-endian cell written on the bus.
// uses-cert: stamp GOLD E4CA-28F4-C3C7-B053
inline std::int32_t busWord(const fakes::BusWrite& write)
{
    std::uint32_t bits = 0;
    for (const std::uint8_t byte : write.data) {
        bits = (bits << kByteWidth) | byte;
    }
    return static_cast<std::int32_t>(bits);
}

/// The complete one-word safeloads of the bus, in order: the data write is
/// followed by the target address.
// uses-cert: stamp GOLD 0271-50CA-D703-0133
inline std::vector<Loaded> loadedCells(const fakes::FakeAdauBus& bus)
{
    const auto& writes = bus.writes();
    std::vector<Loaded> cells;
    for (std::size_t i = 0; i + 1 < writes.size(); i += kWritesPerSafeload) {
        const auto target = busWord(writes[i + 1]);
        cells.push_back({static_cast<std::uint16_t>(target),
                         busWord(writes[i])});
    }
    return cells;
}

/// The words a cell received, in order.
// uses-cert: stamp GOLD DBF1-5AD8-1C77-ABBF
inline std::vector<std::int32_t> wordsOf(
    const fakes::FakeAdauBus& bus, std::uint16_t cell)
{
    std::vector<std::int32_t> words;
    for (const Loaded& loaded : loadedCells(bus)) {
        if (loaded.cell == cell) {
            words.push_back(loaded.word);
        }
    }
    return words;
}

}  // namespace dsp::test
