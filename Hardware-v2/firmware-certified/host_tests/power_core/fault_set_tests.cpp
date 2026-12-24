// uses-cert: stamp-file GOLD 4FEB-2770-B388-FC9A
/// @file
/// Host tests of the fault names of REG0C.

#include <gtest/gtest.h>

#include "power/bq25896_registers.hpp"
#include "power/fault_set.hpp"

namespace {

using power::ChargeFault;
using power::FaultSet;
using power::FaultState;

}  // namespace

// uses-cert: stamp GOLD 9A30-70D6-391C-9CAC
TEST(FaultSet, TheDefaultHoldsNoFault)
{
    const FaultSet faults;
    EXPECT_EQ(faults.watchdog(), FaultState::Clear);
    EXPECT_EQ(faults.boost(), FaultState::Clear);
    EXPECT_EQ(faults.charge(), ChargeFault::None);
    EXPECT_EQ(faults.battery(), FaultState::Clear);
    EXPECT_EQ(faults.thermistor(), FaultState::Clear);
}

// uses-cert: stamp GOLD B97A-9283-7022-B95F
TEST(FaultSet, EveryNameReadsItsOwnBits)
{
    EXPECT_EQ(FaultSet{power::kWatchdogFaultBit}.watchdog(),
              FaultState::Raised);
    EXPECT_EQ(FaultSet{power::kBoostFaultBit}.boost(), FaultState::Raised);
    EXPECT_EQ(FaultSet{power::kBatteryFaultBit}.battery(),
              FaultState::Raised);
    EXPECT_EQ(FaultSet{power::kNtcFaultMask}.thermistor(),
              FaultState::Raised);
    EXPECT_EQ(FaultSet{power::kChargeFaultMask}.charge(),
              ChargeFault::SafetyTimer);
}
