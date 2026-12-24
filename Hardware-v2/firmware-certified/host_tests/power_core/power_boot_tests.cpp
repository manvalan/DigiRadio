// uses-cert: stamp-file GOLD A4CA-830C-E506-677E
/// @file
/// Host tests of the start-up order of the power chapter.

#include <algorithm>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "../boot_core/fake_restart_pending.hpp"
#include "gate_rig.hpp"
#include "power/bq25896_registers.hpp"
#include "power/power_boot.hpp"
#include "power_core_test_constants.hpp"
#include "recording_i2c_bus.hpp"

namespace {

using platform::PlatformError;
using platform_test::FakeGpioPin;
using Log = std::vector<std::string>;

/// Name of a low drive of the enable line in the shared log.
constexpr char kLogEnableLow[] = "enable low";
/// Name of a high drive of the enable line in the shared log.
constexpr char kLogEnableHigh[] = "enable high";

/// Name of a write of the register in the shared log.
// uses-cert: stamp GOLD 162B-42CE-D33B-8D8A
std::string writeEntry(power::ChargerRegister reg)
{
    return "write " + std::to_string(reg.value());
}

/// Enable line that writes its drives into the shared log.
// uses-cert: stamp GOLD 52D8-BD09-E05F-A9A8
class LoggingPin final : public platform::IGpioPin {
public:
    // uses-cert: stamp GOLD 2172-2294-73F5-7C38
    explicit LoggingPin(Log& log) : log_{log} {}

    // uses-cert: stamp GOLD D97E-8C87-380F-C299
    [[nodiscard]] platform::PlatformStatus setOutput(
        core::PinLevel level) override
    {
        log_.emplace_back(level == core::PinLevel::Low
                              ? kLogEnableLow
                              : kLogEnableHigh);
        return inner.setOutput(level);
    }

    // uses-cert: stamp GOLD 9716-5AC6-F272-2E96
    [[nodiscard]] platform::PlatformResult<core::PinLevel> readLevel()
        const override
    {
        return inner.readLevel();
    }

    // uses-cert: stamp GOLD 5105-6C7A-66DD-114F
    [[nodiscard]] platform::PlatformStatus releaseToHighZ() override
    {
        return inner.releaseToHighZ();
    }

    /// The pin behind the log.
    FakeGpioPin inner;

private:
    Log& log_;
};

/// Charger bus that writes its register writes into the shared log.
// uses-cert: stamp GOLD 2E7E-C664-05EC-C1D0
class LoggingBus final : public platform::II2cBus {
public:
    // uses-cert: stamp GOLD 44ED-2E9F-75A9-5C88
    explicit LoggingBus(Log& log) : log_{log} {}

    // uses-cert: stamp GOLD E6BF-23A5-4ADF-665C
    [[nodiscard]] platform::PlatformStatus probe(
        core::I2cAddress address, platform::I2cTimeout timeout) override
    {
        return inner.probe(address, timeout);
    }

    // uses-cert: stamp GOLD C5E5-3D41-907F-5E96
    [[nodiscard]] platform::PlatformStatus write(
        core::I2cAddress address, std::span<const std::uint8_t> data,
        platform::I2cTimeout timeout) override
    {
        log_.push_back(
            writeEntry(power::ChargerRegister{data.front()}));
        return inner.write(address, data, timeout);
    }

    // uses-cert: stamp GOLD 19C0-6F21-81DA-71E4
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> read(
        core::I2cAddress address, std::span<std::uint8_t> buffer,
        platform::I2cTimeout timeout) override
    {
        return inner.read(address, buffer, timeout);
    }

    // uses-cert: stamp GOLD A084-99EA-4012-E6CB
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> writeRead(
        const platform::I2cExchange& exchange) override
    {
        return inner.writeRead(exchange);
    }

    /// The charger behind the log.
    power_test::RecordingI2cBus inner;

private:
    Log& log_;
};

/// The analog domain over a logged enable line.
// uses-cert: stamp GOLD DADD-D122-9C62-4C51
struct LoggedDomain {
    Log log;
    LoggingPin enable{log};
    platform::PowerRails rails{enable};
    platform_test::FakeAnalogPins analog;
    platform::AnalogGate gate{
        rails, platform::AnalogPins::fromSource(analog.source),
        fakes::kNoRestart};
};

/// A boot over the logged domain and a logged charger.
// uses-cert: stamp GOLD 055C-2034-C50E-00FD
struct BootRig {
    LoggedDomain domain;
    LoggingBus bus{domain.log};
    power::Bq25896 charger{bus};
    power::PowerBoot boot{
        {domain.gate, charger,
         *power::ChargeLimit::make(power::kMaxCharge)}};
};

}  // namespace

// uses-cert: stamp GOLD CBE4-3130-77C8-FE3B
TEST(PowerBoot, CutsTheAnalogDomainThenConfiguresTheCharger)
{
    BootRig rig;
    ASSERT_TRUE(rig.boot.run().has_value());
    ASSERT_GE(rig.domain.log.size(), 2U);
    EXPECT_EQ(rig.domain.log[0], kLogEnableLow);
    EXPECT_EQ(rig.domain.log[1], writeEntry(power::kRegChargeCurrent));
}

// uses-cert: stamp GOLD BE61-9797-BF3D-C53B
TEST(PowerBoot, NeverEnablesTheAnalogDomain)
{
    BootRig rig;
    ASSERT_TRUE(rig.boot.run().has_value());
    EXPECT_EQ(std::ranges::count(rig.domain.log, kLogEnableHigh), 0);
    EXPECT_FALSE(rig.domain.rails.analogEnabled());
}

// uses-cert: stamp GOLD AE8E-7CCC-A5ED-DED3
TEST(PowerBoot, ReturnsTheStartupReport)
{
    BootRig rig;
    rig.bus.inner.setByte(
        power::kRegFault, power_test::kWatchdogFaultByte);
    const auto report = rig.boot.run();
    ASSERT_TRUE(report.has_value());
    EXPECT_EQ(report->watchdog, power::WatchdogHistory::Expired);
}

// uses-cert: stamp GOLD 5305-5A43-1045-D96D
TEST(PowerBoot, ConfiguresTheChargerWhenTheGateFails)
{
    BootRig rig;
    rig.domain.enable.inner.failNext(PlatformError::Busy);
    const auto report = rig.boot.run();
    ASSERT_FALSE(report.has_value());
    EXPECT_EQ(report.error(), PlatformError::Busy);
    EXPECT_EQ(rig.bus.inner.byteAt(power::kRegChargeCurrent),
              power_test::kSafeChargeByte);
}

// uses-cert: stamp GOLD 8B14-75A5-8F9E-64A2
TEST(PowerBoot, ReportsAChargerFailureWithTheAnalogDomainOff)
{
    BootRig rig;
    rig.bus.inner.inject({.refusedWrite = power::kRegChargeCurrent});
    const auto report = rig.boot.run();
    ASSERT_FALSE(report.has_value());
    EXPECT_EQ(report.error(), PlatformError::Nack);
    EXPECT_EQ(rig.domain.log[0], kLogEnableLow);
}

// uses-cert: stamp GOLD DC10-9BB9-FE2D-E64D
TEST(PowerBoot, ReturnsTheFirstOfTwoErrors)
{
    BootRig rig;
    rig.domain.enable.inner.failNext(PlatformError::Busy);
    rig.bus.inner.inject({.refusedWrite = power::kRegChargeCurrent});
    const auto report = rig.boot.run();
    ASSERT_FALSE(report.has_value());
    EXPECT_EQ(report.error(), PlatformError::Busy);
}
