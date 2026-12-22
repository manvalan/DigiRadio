// uses-cert: stamp-file GOLD D0E5-CD71-126B-5C39
/// @file
/// What the writes of the fake bus put into one parameter cell.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "dsp/safeload.hpp"
#include "fakes.hpp"
#include "service_bench.hpp"

namespace dsp::test {

/// Every word these writes put into a parameter cell, in order.
// uses-cert: stamp GOLD 2AB1-A3DC-F009-62D2
inline std::vector<Buffer> sentToCell(
    std::span<const dsp::fakes::BusWrite> writes, std::uint16_t cell)
{
    std::vector<Buffer> words;
    for (const auto& write : writes) {
        const std::size_t cells = write.data.size() / dsp::kCellBytes;
        if (write.address <= cell && cell < write.address + cells) {
            const auto at = write.data.begin()
                + (cell - write.address) * dsp::kCellBytes;
            words.emplace_back(at, at + dsp::kCellBytes);
        }
    }
    return words;
}

}  // namespace dsp::test
