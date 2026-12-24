// uses-cert: stamp-file GOLD 56F5-B755-F30A-AA0E
/// @file
/// Host tests of the property values that refuse what the chip cannot use.

#include <gtest/gtest.h>

#include <algorithm>

#include "property_test_constants.hpp"
#include "radio/audio_properties.hpp"
#include "radio/dab_properties.hpp"
#include "radio/fm_settings.hpp"
#include "radio/post_boot_plan.hpp"
#include "radio/running_application.hpp"

namespace {

using radio::RadioError;

/// True when the value was refused as a bad argument.
template <typename T>
// uses-cert: stamp GOLD 77BE-3FF9-8A16-5F00
bool isRefused(const radio::RadioResult<T>& made)
{
    return !made && made.error() == RadioError::BadArgument;
}

/// Following asks for more events; the values after BOOT do not move.
// uses-cert: stamp GOLD 5969-7160-6847-00C4
TEST(PropertySettings, FollowingAsksMoreEventsThanTheBootPlan)
{
    const auto plan = radio::PostBootPlan::forBand(radio::Band::Dab);
    const auto boot = std::ranges::find(
        plan, radio::PropertyId::DabEventIntSource, &radio::Property::id);
    ASSERT_NE(boot, plan.end());
    EXPECT_EQ(boot->value().low(),
              std::byte{radio_test::kEventSourceAfterBoot});
    const auto following = radio::DabProperties::eventIntSource(
        radio::DabEventSource::Following);
    EXPECT_EQ(following.value().low(),
              std::byte{radio_test::kEventSourceFollowing});
}

}  // namespace

/// Only the rate of the DSP bus is a sample rate.
// uses-cert: stamp GOLD AD65-2943-F971-1C82
TEST(PropertySettings, SampleRateIsTheBusRate)
{
    EXPECT_TRUE(radio::AudioSampleRate::make(radio_test::kGoodRate));
    EXPECT_TRUE(isRefused(
        radio::AudioSampleRate::make(radio_test::kOtherRate)));
}

/// Seek limits stay in the band, on the chip grid, in order.
// uses-cert: stamp GOLD 9046-F097-ED1A-5305
TEST(PropertySettings, SeekBandRefusesBadLimits)
{
    const auto low = radio_test::kSeekLow;
    const auto high = radio_test::kSeekHigh;
    EXPECT_TRUE(radio::FmSeekBand::make(low, high));
    EXPECT_TRUE(isRefused(radio::FmSeekBand::make(high, low)));
    for (const auto khz : radio_test::kBadSeek) {
        EXPECT_TRUE(isRefused(radio::FmSeekBand::make(khz, high)));
        EXPECT_TRUE(isRefused(radio::FmSeekBand::make(low, khz)));
    }
}

/// The spacing is one of the chip, and the FIFO depth is not zero.
// uses-cert: stamp GOLD 31FE-923E-2640-599A
TEST(PropertySettings, SpacingAndFifoDepthRefuseBadValues)
{
    EXPECT_TRUE(radio::FmSeekSpacing::make(radio_test::kGoodSpacing));
    EXPECT_TRUE(isRefused(
        radio::FmSeekSpacing::make(radio_test::kBadSpacing)));
    EXPECT_TRUE(radio::RdsFifoDepth::make(1));
    EXPECT_TRUE(isRefused(radio::RdsFifoDepth::make(0)));
}

/// The bootloader is NotBooted and the other application WrongBand.
// uses-cert: stamp GOLD 1208-9F42-86F9-0593
TEST(RunningApplication, FromRejectsBootloaderAndOtherBand)
{
    using radio::RunningApplication;
    using radio::SysImage;
    const auto loader =
        RunningApplication::from(SysImage::Bootloader, radio::Band::Fm);
    const auto other =
        RunningApplication::from(SysImage::DabApplication, radio::Band::Fm);
    ASSERT_FALSE(loader);
    ASSERT_FALSE(other);
    EXPECT_EQ(loader.error(), RadioError::NotBooted);
    EXPECT_EQ(other.error(), RadioError::WrongBand);
    const auto running =
        RunningApplication::from(SysImage::DabApplication, radio::Band::Dab);
    ASSERT_TRUE(running);
    EXPECT_EQ(running->band(), radio::Band::Dab);
}
