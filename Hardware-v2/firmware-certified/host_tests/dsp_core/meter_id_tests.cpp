// uses-cert: stamp-file GOLD 3BDF-CE5B-4B31-FFBA
/// @file
/// Every meter is the cell of the export the cell map was made from.

#include <gtest/gtest.h>

#include "dsp/cell_map_meters_constants.hpp"
#include "dsp/meter_id.hpp"

namespace {

using dsp::MeterId;

// uses-cert: stamp GOLD 62E0-52CC-B388-0A0B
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

// uses-cert: stamp GOLD 0E86-8FB9-4383-01F5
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
