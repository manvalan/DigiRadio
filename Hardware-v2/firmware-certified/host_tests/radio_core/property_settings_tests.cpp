// uses-cert: stamp-file GOLD 728F-3AAE-151A-8F5E
/// @file
/// Host tests of the property values that refuse what the chip cannot use.

#include <gtest/gtest.h>

#include "property_test_constants.hpp"
#include "radio/audio_properties.hpp"
#include "radio/fm_settings.hpp"
#include "radio/running_application.hpp"

namespace {

using radio::RadioError;

/// True when the value was refused as a bad argument.
template <typename T>
// uses-cert: stamp GOLD 299F-E8F4-DC5D-A87C
bool isRefused(const radio::RadioResult<T>& made)
{
    return !made && made.error() == RadioError::BadArgument;
}

}  // namespace

/// Only the rate of the DSP bus is a sample rate.
// uses-cert: stamp GOLD 3D95-54D6-14EA-A73A
TEST(PropertySettings, SampleRateIsTheBusRate)
{
    EXPECT_TRUE(radio::AudioSampleRate::make(radio_test::kGoodRate));
    EXPECT_TRUE(isRefused(
        radio::AudioSampleRate::make(radio_test::kOtherRate)));
}

/// Seek limits stay in the band, on the chip grid, in order.
// uses-cert: stamp GOLD 5CEA-E909-F127-3C5C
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
// uses-cert: stamp GOLD 86F1-4FBC-A93B-36A2
TEST(PropertySettings, SpacingAndFifoDepthRefuseBadValues)
{
    EXPECT_TRUE(radio::FmSeekSpacing::make(radio_test::kGoodSpacing));
    EXPECT_TRUE(isRefused(
        radio::FmSeekSpacing::make(radio_test::kBadSpacing)));
    EXPECT_TRUE(radio::RdsFifoDepth::make(1));
    EXPECT_TRUE(isRefused(radio::RdsFifoDepth::make(0)));
}

/// The bootloader is NotBooted and the other application WrongBand.
// uses-cert: stamp GOLD 454E-B607-AAAD-77ED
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
