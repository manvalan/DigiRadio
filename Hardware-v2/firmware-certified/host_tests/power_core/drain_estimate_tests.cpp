// uses-cert: stamp-file GOLD 15FF-DB91-48BA-30C4
/// @file
/// Host tests of the estimates of the current, power and energy on battery.

#include <cstdint>

#include <gtest/gtest.h>

#include "drain_test_constants.hpp"
#include "electrical_samples.hpp"
#include "power/drain_estimate.hpp"
#include "power/electrical_constants.hpp"

namespace {

using power::ElectricalHistory;
using power_test::kHalfCharge;
using power_test::SamplerRig;

/// Rounds one a minute from the given minute, the SOC falling by the steps
/// each minute.
// uses-cert: stamp GOLD 3A22-411A-D86D-00C7
void run(SamplerRig& rig, const power_test::Run& part)
{
    for (std::uint32_t at = 0; at < part.minutes; ++at) {
        const auto soc = static_cast<std::uint16_t>(
            part.soc - part.stepsPerMinute * at);
        rig.status = part.vbus == power::VbusPresence::Present
            ? power_test::onUsb(soc)
            : power_test::onBattery(soc);
        rig.roundAt((part.first + at) * power_test::kMinuteMs);
    }
}

/// The window estimate of the rig.
// uses-cert: stamp GOLD 6F73-A1B9-6544-BBF9
std::optional<power::WindowEstimate> windowOf(const SamplerRig& rig)
{
    return rig.cell.read([](const ElectricalHistory& history) {
        return power::windowEstimate(history, power::kCellCapacity);
    });
}

/// The energy since the input left.
// uses-cert: stamp GOLD A5E3-4584-2971-C7A6
std::optional<core::Energy<core::mWh>> energyOf(const SamplerRig& rig)
{
    return rig.cell.read([](const ElectricalHistory& history) {
        return power::energySinceUnplug(history, power::kCellEnergy);
    });
}

}  // namespace

// uses-cert: stamp GOLD 98F4-BF00-2C6D-90B8
TEST(RateCurrent, ScalesCrateByTheNameplateCharge)
{
    const auto current = power::rateCurrent(
        power_test::onBattery(kHalfCharge), power::kCellCapacity);
    ASSERT_TRUE(current.has_value());
    EXPECT_EQ(current->value(), power_test::kRateCurrentMa);
}

// uses-cert: stamp GOLD 062F-7BAC-E6E8-5917
TEST(RateCurrent, IsAbsentWithVbusOrWithoutKnowingIt)
{
    power::PowerStatus status = power_test::onUsb(kHalfCharge);
    EXPECT_FALSE(power::rateCurrent(status, power::kCellCapacity));
    status.reading->vbus.reset();
    EXPECT_FALSE(power::rateCurrent(status, power::kCellCapacity));
    status.reading.reset();
    EXPECT_FALSE(power::rateCurrent(status, power::kCellCapacity));
}

// uses-cert: stamp GOLD 727B-1D14-E362-AFFF
TEST(RateCurrent, IsAbsentWithoutAFallingRate)
{
    power::PowerStatus status = power_test::onBattery(kHalfCharge);
    status.level->service.rate = power::ChargeRate{0};
    EXPECT_FALSE(power::rateCurrent(status, power::kCellCapacity));
    status.level->service.rate =
        power::ChargeRate{-power_test::kDrainRate};
    EXPECT_FALSE(power::rateCurrent(status, power::kCellCapacity));
    status.level->service.rate.reset();
    EXPECT_FALSE(power::rateCurrent(status, power::kCellCapacity));
}

// uses-cert: stamp GOLD EF1E-4384-8CD3-F047
TEST(WindowEstimate, AveragesTheFallOfSocOverTheRun)
{
    SamplerRig rig;
    run(rig, power_test::kHalfHour);
    const auto window = windowOf(rig);
    ASSERT_TRUE(window.has_value());
    EXPECT_EQ(window->current.value(), power_test::kWindowCurrentMa);
    EXPECT_EQ(window->quantization.value(), power_test::kWindowErrorMa);
    EXPECT_EQ(window->power.value(), power_test::kWindowPowerMw);
    EXPECT_EQ(window->span.value(), power_test::kHalfHourSeconds);
}

// uses-cert: stamp GOLD 32E5-7D3C-9E70-7956
TEST(WindowEstimate, NeedsTenMinutesOnBattery)
{
    SamplerRig rig;
    run(rig, power_test::kTenMinutesShort);
    EXPECT_FALSE(windowOf(rig).has_value());
    run(rig, power_test::kEleventhMinute);
    EXPECT_TRUE(windowOf(rig).has_value());
}

// uses-cert: stamp GOLD B556-8BA1-C840-EC40
TEST(WindowEstimate, NeedsAFallOfFourSteps)
{
    SamplerRig rig;
    run(rig, power_test::kStill);
    EXPECT_FALSE(windowOf(rig).has_value());
}

// uses-cert: stamp GOLD C810-CAFD-6CD7-54AF
TEST(WindowEstimate, CountsAFallOfExactlyFourSteps)
{
    SamplerRig rig;
    run(rig, power_test::kStillTenMinutes);
    run(rig, power_test::kFourStepsLower);
    EXPECT_TRUE(windowOf(rig).has_value());
}

// uses-cert: stamp GOLD 6932-B5F3-D19A-9393
TEST(WindowEstimate, LeavesOutAFallOfThreeSteps)
{
    SamplerRig rig;
    run(rig, power_test::kStillTenMinutes);
    run(rig, power_test::kThreeStepsLower);
    EXPECT_FALSE(windowOf(rig).has_value());
}

/// A sample whose VBUS was not read ends the run: the window starts again
/// after it, here too short to count.
// uses-cert: stamp GOLD 831D-1C18-5BB1-1668
TEST(WindowEstimate, StartsAgainAfterAnUnreadVbus)
{
    SamplerRig rig;
    run(rig, power_test::kHalfHour);
    rig.status = power_test::onBattery(kHalfCharge);
    rig.status.reading->vbus.reset();
    rig.roundAt(power_test::kUnreadVbusMinute * power_test::kMinuteMs);
    run(rig, power_test::kAfterTheUnread);
    EXPECT_FALSE(windowOf(rig).has_value());
}

// uses-cert: stamp GOLD 601D-E379-2A6D-CAD3
TEST(WindowEstimate, TakesOnlyTheContinuousStretch)
{
    SamplerRig rig;
    run(rig, power_test::kHalfHour);
    run(rig, power_test::kAfterAGap);
    EXPECT_FALSE(windowOf(rig).has_value());
}

// uses-cert: stamp GOLD 36C5-D4C4-4299-1510
TEST(WindowEstimate, StartsAgainAfterTheInput)
{
    SamplerRig rig;
    run(rig, power_test::kHalfHour);
    run(rig, power_test::kPluggedAfter);
    EXPECT_FALSE(windowOf(rig).has_value());
}

// uses-cert: stamp GOLD 40BB-B1B7-90B2-D7B3
TEST(EnergySinceUnplug, CountsFromTheFirstMinuteOnBattery)
{
    SamplerRig rig;
    run(rig, power_test::kPluggedBefore);
    run(rig, power_test::kHalfHour);
    const auto energy = energyOf(rig);
    ASSERT_TRUE(energy.has_value());
    EXPECT_EQ(energy->value(), power_test::kEnergyMwh);
}

// uses-cert: stamp GOLD B41B-8B7F-C04A-A41B
TEST(EnergySinceUnplug, IsAbsentWhenNoUnplugWasSeen)
{
    SamplerRig rig;
    run(rig, power_test::kHalfHour);
    EXPECT_FALSE(energyOf(rig).has_value());
}

// uses-cert: stamp GOLD E83E-62AD-5843-F561
TEST(EnergySinceUnplug, IsAbsentAfterAHole)
{
    SamplerRig rig;
    run(rig, power_test::kPluggedBefore);
    run(rig, power_test::kAfterAGap);
    EXPECT_FALSE(energyOf(rig).has_value());
}

// uses-cert: stamp GOLD 3C4E-2D7D-AC6D-F0CE
TEST(Drain, IsEmptyWhileVbusIsThereWhateverTheHistory)
{
    SamplerRig rig;
    run(rig, power_test::kPluggedBefore);
    run(rig, power_test::kHalfHour);
    const auto drain = rig.cell.read([](const ElectricalHistory& history) {
        return power::drainOf(
            power_test::onUsb(power_test::kHalfCharge), history);
    });
    EXPECT_FALSE(drain.rate.has_value());
    EXPECT_FALSE(drain.window.has_value());
    EXPECT_FALSE(drain.sinceUnplug.has_value());
}
