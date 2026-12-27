// uses-cert: stamp-file GOLD C60E-36D3-88CC-623A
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
// uses-cert: stamp GOLD 1D32-C766-BE2E-02CE
struct Loaded {
    /// Target cell.
    std::uint16_t cell;
    /// Word it received.
    std::int32_t word;
    /// Field by field comparison.
    bool operator==(const Loaded&) const = default;
};

/// Value of a big-endian cell written on the bus.
// uses-cert: stamp GOLD 9874-F273-2389-A9AF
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
// uses-cert: stamp GOLD 9B7E-6949-1483-84D4
inline bool fillsSlot(const fakes::BusWrite& write)
{
    return write.data.size() == kOneWordBytes.size()
        && write.address >= kSafeloadDataAddress
        && write.address < kSafeloadTargetAddress;
}

/// Every cell loaded by a safeload of the bus, in order. Other writes are
/// passed over.
// uses-cert: stamp GOLD 649D-FC8E-826F-BA73
inline std::vector<Loaded> loadedCells(const fakes::FakeAdauBus& bus)
{
    std::vector<Loaded> cells;
    std::vector<std::int32_t> slots;
    std::uint16_t target = 0;
    for (const fakes::BusWrite& write : bus.writes()) {
        if (fillsSlot(write)) {
            // A safeload starts at the first slot: what a failed one left
            // behind is not loaded with the next.
            if (write.address == kSafeloadDataAddress) {
                slots.clear();
            }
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
// uses-cert: stamp GOLD 1F54-2F74-5BAC-5F58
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
