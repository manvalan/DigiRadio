// uses-cert: stamp-file GOLD 692D-4BB3-A2FB-3C2E
/// @file
/// A power monitor over a fake charger, gauge and alert line, shared by the
/// tests of the monitor.
#pragma once

#include <cstdint>
#include <utility>
#include <vector>

#include "fake_battery_fitment.hpp"
#include "fake_gpio_pin.hpp"
#include "fake_i2c_bus.hpp"
#include "platform/board_constants.hpp"
#include "power/charge_keeper.hpp"
#include "power/max17048_registers.hpp"
#include "power/power_monitor.hpp"
#include "power_chapter_test_constants.hpp"
#include "power_core_test_constants.hpp"
#include "recording_i2c_bus.hpp"

namespace power_test {

/// The fake buses and alert line a monitor watches.
// uses-cert: stamp GOLD 2157-A103-13B1-7C7B
struct FakeBoard {
    /// Bus of the charger.
    power_test::RecordingI2cBus bus;
    /// Bus of the gauge.
    platform_test::FakeI2cBus gaugeBus;
    /// The alert line.
    platform_test::FakeGpioPin pin;
};

/// A monitor over a fake charger, gauge and alert line.
// uses-cert: stamp GOLD A5C9-A560-98FE-878F
struct MonitorRig : FakeBoard {
    // uses-cert: stamp GOLD C275-441E-45AB-32E4
    MonitorRig()
    {
        pin.setInputLevel(core::PinLevel::High);
        // As at the start of the board: the charger holds the safe
        // configuration before the first poll.
        (void)charger.configureSafeCharge(
            *power::ChargeLimit::make(power::kMaxCharge));
    }

    /// Puts a MAX17048 on the bus.
    // uses-cert: stamp GOLD 1960-2F9C-DF79-1382
    void addGauge()
    {
        gaugeWord(power::kRegVersion, {power_test::kVersionHighByte,
                                       power_test::kVersionLowByte});
        gaugeWord(power::kRegVcell, {power_test::kVcellHighByte,
                                     power_test::kVcellLowByte});
        gaugeWord(power::kRegSoc,
                  {power_test::kSocHighByte, power_test::kSocLowByte});
    }

    /// Sets one gauge register.
    // uses-cert: stamp GOLD 6640-CAFE-C31E-F77B
    void gaugeWord(power::GaugeRegister reg, std::vector<std::uint8_t> bytes)
    {
        gaugeBus.setRegister(
            platform::kAddrMax17048, reg.value(), std::move(bytes));
    }

    power::Bq25896 charger{bus};
    power::Max17048 gauge{gaugeBus};
    power::PowerAlert alert{pin};
    power_test::FakeBatteryFitment fitment;
    power::ChargeKeeper keeper{
        {charger, fitment,
         power::ChargeSafety::fromBoot(power::StartupReport{}),
         *power::ChargeLimit::make(power::kMaxCharge)}};
    power::GaugeKeeper gaugeKeeper{gauge};
    power::PowerMonitor monitor{charger, gaugeKeeper, alert, keeper};
};

}  // namespace power_test
