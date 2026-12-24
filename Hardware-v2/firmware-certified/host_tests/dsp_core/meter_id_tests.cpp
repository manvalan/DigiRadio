// uses-cert: stamp-file GOLD 6ACB-5455-D10A-CCC1
/// @file
/// Every meter is the cell of the export the cell map was made from.

#include <gtest/gtest.h>

#include "dsp/cell_map_meters_constants.hpp"
#include "dsp/meter_id.hpp"

namespace {

using dsp::MeterId;

// uses-cert: stamp GOLD A2BA-B6F4-10C1-D1EA
TEST(MeterIdTest, InputMetersAreTheCellsOfTheExport)
{
    EXPECT_EQ(meterCell(MeterId::RadioLeft), dsp::kCellMeterRadioLeft);
    EXPECT_EQ(meterCell(MeterId::RadioRight), dsp::kCellMeterRadioRight);
    EXPECT_EQ(meterCell(MeterId::BluetoothLeft),
        dsp::kCellMeterBluetoothLeft);
    EXPECT_EQ(meterCell(MeterId::BluetoothRight),
        dsp::kCellMeterBluetoothRight);
    EXPECT_EQ(meterCell(MeterId::Esp32Left), dsp::kCellMeterEsp32Left);
    EXPECT_EQ(meterCell(MeterId::Esp32Right), dsp::kCellMeterEsp32Right);
}

// uses-cert: stamp GOLD 1904-000F-DC0F-568E
TEST(MeterIdTest, OutputMetersAreTheCellsOfTheExport)
{
    EXPECT_EQ(meterCell(MeterId::OutBluetoothLeft),
        dsp::kCellMeterOutBluetoothLeft);
    EXPECT_EQ(meterCell(MeterId::OutBluetoothRight),
        dsp::kCellMeterOutBluetoothRight);
    EXPECT_EQ(meterCell(MeterId::OutLineLeft), dsp::kCellMeterOutLineLeft);
    EXPECT_EQ(meterCell(MeterId::OutLineRight), dsp::kCellMeterOutLineRight);
}

}  // namespace
