// uses-cert: stamp-file GOLD F29B-1584-2290-14B4
/// @file
/// What the compressor tables of the fake chip hold, shared by the host
/// tests of the curves.
#pragma once

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>

#include "dsp/cell_read.hpp"
#include "service_bench.hpp"
#include "sound_test_constants.hpp"

namespace dsp::test {

/// The word the chip holds at a place of a table.
// uses-cert: stamp GOLD AF71-C175-F653-B33A
inline std::int32_t held(Bench& bench, std::uint16_t table, std::size_t at)
{
    const auto cell = static_cast<std::uint16_t>(table + at);
    return dsp::readCellWord(bench.parts.bus, cell).value();
}

/// Every table holds these words at its first, last curve and extra place.
// uses-cert: stamp GOLD C1F3-3ED8-ED45-B239
inline void expectTables(Bench& bench, const CurveProbe& probe)
{
    for (const std::uint16_t table : kCompressorTables) {
        EXPECT_EQ(held(bench, table, 0), probe.first);
        EXPECT_EQ(held(bench, table, kLastPoint), probe.last);
        EXPECT_EQ(held(bench, table, kExtraWord), probe.extra);
    }
}

}  // namespace dsp::test
