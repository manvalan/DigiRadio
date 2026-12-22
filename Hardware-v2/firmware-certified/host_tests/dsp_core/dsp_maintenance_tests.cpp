// uses-cert: stamp-file GOLD FAF3-C997-EFB6-3375
/// @file
/// Host tests of lending the chip to another program.

#include <gtest/gtest.h>

#include "service_bench.hpp"

/// A running chip is lent out; the next step after its return downloads the
/// program again.
// uses-cert: stamp GOLD B49B-1C65-12B3-C1BA
TEST(DspService, MaintenanceLendsTheChipAndReloadsTheProgram)
{
    dsp::test::Bench bench;
    bench.step();
    ASSERT_TRUE(bench.service.beginMaintenance());
    EXPECT_EQ(bench.service.state(), dsp::DspState::Maintenance);
    const auto lent = bench.board.log.size();
    bench.step();
    EXPECT_EQ(bench.board.log.size(), lent);
    EXPECT_EQ(dsp::stateToken(bench.service.state()), "eeprom");
    bench.service.endMaintenance();
    bench.step();
    EXPECT_EQ(bench.service.state(), dsp::DspState::Running);
    EXPECT_GT(bench.board.log.size(), lent);
}

/// Without the supply there is nothing to lend, and a supply lost while the
/// chip is lent ends in AnalogOff, which a later return does not change.
// uses-cert: stamp GOLD 2A57-3CC3-E889-A032
TEST(DspService, NoMaintenanceWithoutSupply)
{
    dsp::test::Bench bench;
    bench.board.power.switchOff();
    bench.step();
    EXPECT_EQ(bench.service.beginMaintenance().error(),
        dsp::DspError::NotPowered);
    bench.board.power.switchOn();
    bench.step();
    ASSERT_TRUE(bench.service.beginMaintenance());
    bench.board.power.switchOff();
    bench.step();
    bench.service.endMaintenance();
    EXPECT_EQ(bench.service.state(), dsp::DspState::AnalogOff);
}
