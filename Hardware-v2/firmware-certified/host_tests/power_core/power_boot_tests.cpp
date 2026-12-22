// uses-cert: stamp-file GOLD C6DD-8534-4BA4-AC38
/// @file
/// Host tests of the start-up order of the power chapter.

#include <algorithm>
#include <string>
#include <vector>

#include <gtest/gtest.h>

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
// uses-cert: stamp GOLD D4F3-A9A3-0A4F-D924
std::string writeEntry(power::ChargerRegister reg)
{
    return "write " + std::to_string(reg.value());
}

/// Enable line that writes its drives into the shared log.
// uses-cert: stamp GOLD 7378-418C-E005-5CCF
class LoggingPin final : public platform::IGpioPin {
public:
    // uses-cert: stamp GOLD F29C-359E-5080-1639
    explicit LoggingPin(Log& log) : log_{log} {}

    // uses-cert: stamp GOLD C140-DA23-AE05-0F84
    [[nodiscard]] platform::PlatformStatus setOutput(
        core::PinLevel level) override
    {
        log_.emplace_back(level == core::PinLevel::Low
                              ? kLogEnableLow
                              : kLogEnableHigh);
        return inner.setOutput(level);
    }

    // uses-cert: stamp GOLD E7BD-C7D1-E062-8A52
    [[nodiscard]] platform::PlatformResult<core::PinLevel> readLevel()
        const override
    {
        return inner.readLevel();
    }

    // uses-cert: stamp GOLD 0F31-3569-7839-6C4D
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
// uses-cert: stamp GOLD 2C36-D297-83CA-38C9
class LoggingBus final : public platform::II2cBus {
public:
    // uses-cert: stamp GOLD 650D-4E36-0B91-79CC
    explicit LoggingBus(Log& log) : log_{log} {}

    // uses-cert: stamp GOLD 57C9-B9C5-5EBA-5CB9
    [[nodiscard]] platform::PlatformStatus probe(
        core::I2cAddress address, platform::I2cTimeout timeout) override
    {
        return inner.probe(address, timeout);
    }

    // uses-cert: stamp GOLD CB51-B4FC-4E47-29CA
    [[nodiscard]] platform::PlatformStatus write(
        core::I2cAddress address, std::span<const std::uint8_t> data,
        platform::I2cTimeout timeout) override
    {
        log_.push_back(
            writeEntry(power::ChargerRegister{data.front()}));
        return inner.write(address, data, timeout);
    }

    // uses-cert: stamp GOLD 51D6-B791-5867-1266
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> read(
        core::I2cAddress address, std::span<std::uint8_t> buffer,
        platform::I2cTimeout timeout) override
    {
        return inner.read(address, buffer, timeout);
    }

    // uses-cert: stamp GOLD 7F83-8643-ED16-6D78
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
// uses-cert: stamp GOLD 3C73-647C-3115-5627
struct LoggedDomain {
    Log log;
    LoggingPin enable{log};
    platform::PowerRails rails{enable};
    platform_test::FakeAnalogPins analog;
    platform::AnalogGate gate{
        rails, platform::AnalogPins::fromSource(analog.source)};
};

/// A boot over the logged domain and a logged charger.
// uses-cert: stamp GOLD 6013-7295-841C-9DA6
struct BootRig {
    LoggedDomain domain;
    LoggingBus bus{domain.log};
    power::Bq25896 charger{bus};
    power::PowerBoot boot{
        {domain.gate, charger,
         *power::ChargeLimit::make(power::kMaxCharge)}};
};

}  // namespace

// uses-cert: stamp GOLD 1ABB-DD15-0919-3D04
TEST(PowerBoot, CutsTheAnalogDomainThenConfiguresTheCharger)
{
    BootRig rig;
    ASSERT_TRUE(rig.boot.run().has_value());
    ASSERT_GE(rig.domain.log.size(), 2U);
    EXPECT_EQ(rig.domain.log[0], kLogEnableLow);
    EXPECT_EQ(rig.domain.log[1], writeEntry(power::kRegChargeCurrent));
}

// uses-cert: stamp GOLD 9D35-E078-6F48-FB82
TEST(PowerBoot, NeverEnablesTheAnalogDomain)
{
    BootRig rig;
    ASSERT_TRUE(rig.boot.run().has_value());
    EXPECT_EQ(std::ranges::count(rig.domain.log, kLogEnableHigh), 0);
    EXPECT_FALSE(rig.domain.rails.analogEnabled());
}

// uses-cert: stamp GOLD A4DE-F206-9EFF-4E17
TEST(PowerBoot, ReturnsTheStartupReport)
{
    BootRig rig;
    rig.bus.inner.setByte(
        power::kRegFault, power_test::kWatchdogFaultByte);
    const auto report = rig.boot.run();
    ASSERT_TRUE(report.has_value());
    EXPECT_EQ(report->watchdog, power::WatchdogHistory::Expired);
}

// uses-cert: stamp GOLD 7EFC-3E00-8DB4-329C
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

// uses-cert: stamp GOLD 7848-0589-FDC6-7218
TEST(PowerBoot, ReportsAChargerFailureWithTheAnalogDomainOff)
{
    BootRig rig;
    rig.bus.inner.inject({.refusedWrite = power::kRegChargeCurrent});
    const auto report = rig.boot.run();
    ASSERT_FALSE(report.has_value());
    EXPECT_EQ(report.error(), PlatformError::Nack);
    EXPECT_EQ(rig.domain.log[0], kLogEnableLow);
}

// uses-cert: stamp GOLD 21E6-97AE-8B4F-6CE3
TEST(PowerBoot, ReturnsTheFirstOfTwoErrors)
{
    BootRig rig;
    rig.domain.enable.inner.failNext(PlatformError::Busy);
    rig.bus.inner.inject({.refusedWrite = power::kRegChargeCurrent});
    const auto report = rig.boot.run();
    ASSERT_FALSE(report.has_value());
    EXPECT_EQ(report.error(), PlatformError::Busy);
}
