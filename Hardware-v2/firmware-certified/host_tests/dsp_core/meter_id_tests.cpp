// uses-cert: stamp-file GOLD E80E-8AE6-ED1E-0C38
/// @file
/// Every meter is the cell of the export the cell map was made from.

#include <gtest/gtest.h>

#include "dsp/cell_map_v6_meters_constants.hpp"
#include "dsp/meter_id.hpp"

namespace {

using dsp::MeterId;

// uses-cert: stamp GOLD D64A-FFBD-DF11-506B
TEST(MeterIdTest, InputMetersAreTheCellsOfTheExport)
{
    EXPECT_EQ(meterCell(MeterId::RadioLeft), dsp::v6::kCellMeterRadioLeft);
    EXPECT_EQ(meterCell(MeterId::RadioRight), dsp::v6::kCellMeterRadioRight);
    EXPECT_EQ(meterCell(MeterId::BluetoothLeft),
        dsp::v6::kCellMeterBluetoothLeft);
    EXPECT_EQ(meterCell(MeterId::BluetoothRight),
        dsp::v6::kCellMeterBluetoothRight);
    EXPECT_EQ(meterCell(MeterId::Esp32Left), dsp::v6::kCellMeterEsp32Left);
    EXPECT_EQ(meterCell(MeterId::Esp32Right), dsp::v6::kCellMeterEsp32Right);
}

// uses-cert: stamp GOLD BF14-0CDA-4AA9-E65C
TEST(MeterIdTest, OutputMetersAreTheCellsOfTheExport)
{
    EXPECT_EQ(meterCell(MeterId::OutBluetoothLeft),
        dsp::v6::kCellMeterOutBluetoothLeft);
    EXPECT_EQ(meterCell(MeterId::OutBluetoothRight),
        dsp::v6::kCellMeterOutBluetoothRight);
    EXPECT_EQ(meterCell(MeterId::OutLineLeft), dsp::v6::kCellMeterOutLineLeft);
    EXPECT_EQ(meterCell(MeterId::OutLineRight),
    dsp::v6::kCellMeterOutLineRight);
}

}  // namespace
