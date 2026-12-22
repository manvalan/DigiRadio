// uses-cert: stamp-file GOLD 31C0-4008-4BD7-276F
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

/// True for a one-word write to a data slot; the download writes a memory
/// block that starts where the slots are.
// uses-cert: stamp GOLD A1F2-2EA7-C86D-0FB7
inline bool fillsSlot(const fakes::BusWrite& write)
{
    return write.data.size() == kOneWordBytes.size()
        && write.address >= kSafeloadDataAddress
        && write.address < kSafeloadTargetAddress;
}

/// Every cell loaded by a safeload of the bus, in order. Other writes are
/// passed over.
// uses-cert: stamp GOLD 4B19-6DF0-169D-EDF1
inline std::vector<Loaded> loadedCells(const fakes::FakeAdauBus& bus)
{
    std::vector<Loaded> cells;
    std::vector<std::int32_t> slots;
    std::uint16_t target = 0;
    for (const fakes::BusWrite& write : bus.writes()) {
        if (fillsSlot(write)) {
            slots.push_back(busWord(write));
        } else if (write.address == kSafeloadTargetAddress) {
            target = static_cast<std::uint16_t>(busWord(write));
        } else if (write.address == kSafeloadCountAddress) {
            for (const std::int32_t word : slots) {
                cells.push_back({target++, word});
            }
            slots.clear();
        }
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
