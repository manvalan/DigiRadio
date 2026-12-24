// uses-cert: stamp-file GOLD 08F9-0871-4C8F-9391
/// @file
/// What the compressor tables of the fake chip hold, shared by the host
/// tests of the curves.
#pragma once

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>

#include "dsp/cell_read.hpp"
#include "service_bench.hpp"
#include "sound_test_constants.hpp"

namespace dsp::test {

/// The word the chip holds at a place of a table.
// uses-cert: stamp GOLD CD8A-6A6A-65CB-1D72
inline std::int32_t held(Bench& bench, std::uint16_t table, std::size_t at)
{
    const auto cell = static_cast<std::uint16_t>(table + at);
    return dsp::readCellWord(bench.parts.bus, cell).value();
}

/// Transfers asked of the fake bus so far.
// uses-cert: stamp GOLD BE53-17C6-F6F7-F5D7
inline std::size_t busCalls(const Bench& bench)
{
    const auto& log = bench.board.log;
    return static_cast<std::size_t>(std::ranges::count_if(log,
        [](const auto& call) { return call.starts_with("bus."); }));
}

/// Every table holds these words at its first, last curve and extra place.
// uses-cert: stamp GOLD 61BE-2F97-8F08-BE5D
inline void expectTables(Bench& bench, const CurveProbe& probe)
{
    for (const std::uint16_t table : kCompressorTables) {
        EXPECT_EQ(held(bench, table, 0), probe.first);
        EXPECT_EQ(held(bench, table, kLastPoint), probe.last);
        EXPECT_EQ(held(bench, table, kExtraWord), probe.extra);
    }
}

}  // namespace dsp::test
