// uses-cert: stamp-file GOLD 7B2F-A19C-F4D8-571D
/// @file
/// Host tests of the property values that refuse what the chip cannot use.

#include <gtest/gtest.h>

#include "property_test_constants.hpp"
#include "radio/audio_properties.hpp"
#include "radio/fm_settings.hpp"
#include "radio/running_application.hpp"

namespace {

using radio::KiloHertz;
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
// uses-cert: stamp GOLD 2D61-EC53-275B-E997
TEST(PropertySettings, SampleRateIsTheBusRate)
{
    EXPECT_TRUE(radio::AudioSampleRate::make({radio_test::kGoodRateHz}));
    EXPECT_TRUE(isRefused(
        radio::AudioSampleRate::make({radio_test::kOtherRateHz})));
}

/// Seek limits stay in the band, on the chip grid, in order.
// uses-cert: stamp GOLD 70B3-E108-830F-2970
TEST(PropertySettings, SeekBandRefusesBadLimits)
{
    const KiloHertz low{radio_test::kSeekLowKhz};
    const KiloHertz high{radio_test::kSeekHighKhz};
    EXPECT_TRUE(radio::FmSeekBand::make(low, high));
    EXPECT_TRUE(isRefused(radio::FmSeekBand::make(high, low)));
    for (const auto khz : radio_test::kBadSeekKhz) {
        EXPECT_TRUE(isRefused(radio::FmSeekBand::make({khz}, high)));
        EXPECT_TRUE(isRefused(radio::FmSeekBand::make(low, {khz})));
    }
}

/// The spacing is one of the chip, and the FIFO depth is not zero.
// uses-cert: stamp GOLD 6324-0DB9-5FEC-8A69
TEST(PropertySettings, SpacingAndFifoDepthRefuseBadValues)
{
    EXPECT_TRUE(radio::FmSeekSpacing::make({radio_test::kGoodSpacingKhz}));
    EXPECT_TRUE(isRefused(
        radio::FmSeekSpacing::make({radio_test::kBadSpacingKhz})));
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
