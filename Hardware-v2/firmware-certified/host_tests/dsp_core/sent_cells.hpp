// uses-cert: stamp-file GOLD 3963-A449-B744-4040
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
// uses-cert: stamp GOLD 125C-28C4-EC5C-1179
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
