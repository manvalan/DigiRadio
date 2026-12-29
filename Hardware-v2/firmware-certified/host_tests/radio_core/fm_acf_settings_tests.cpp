// uses-cert: stamp-file GOLD 279C-3CEF-76F2-B17B
/// @file
/// Host tests of the FM soft mute, high cut and blend settings: each one
/// refuses what the chip cannot take and gives the code of AN649.

#include <gtest/gtest.h>

#include "fm_acf_test_constants.hpp"
#include "radio/fm_acf_settings.hpp"

namespace {

using radio::AcfFeature;
using radio::AcfMetric;
using radio::RadioError;
using namespace radio_test;

using RssiLimits = radio::AcfLimits<AcfMetric::Rssi>;
using SnrLimits = radio::AcfLimits<AcfMetric::Snr>;
using MultipathLimits = radio::AcfLimits<AcfMetric::Multipath>;

/// True when the value was refused as a bad argument.
template <typename T>
// uses-cert: stamp GOLD 4FA8-5DD2-0B1F-A210
bool isRefused(const radio::RadioResult<T>& made)
{
    return !made && made.error() == RadioError::BadArgument;
}

}  // namespace

/// RSSI: XMAX above XMIN, both in -20..120 dBuV.
// uses-cert: stamp GOLD 937B-AD2C-CC39-ED7D
TEST(FmAcfSettings, RssiLimitsKeepTheirRangeAndOrder)
{
    EXPECT_TRUE(RssiLimits::make(kRssiTop, kRssiBottom));
    EXPECT_TRUE(isRefused(RssiLimits::make(kRssiAboveTop, kRssiLow)));
    EXPECT_TRUE(isRefused(RssiLimits::make(kRssiHigh, kRssiBelowBottom)));
    EXPECT_TRUE(isRefused(RssiLimits::make(kRssiLow, kRssiHigh)));
    EXPECT_TRUE(isRefused(RssiLimits::make(kRssiHigh, kRssiHigh)));
}

/// SNR: XMAX above XMIN, both in -20..64 dB.
// uses-cert: stamp GOLD 0912-560A-D652-951B
TEST(FmAcfSettings, SnrLimitsKeepTheirRangeAndOrder)
{
    EXPECT_TRUE(SnrLimits::make(kSnrTop, kSnrBottom));
    EXPECT_TRUE(isRefused(SnrLimits::make(kSnrAboveTop, kSnrLow)));
    EXPECT_TRUE(isRefused(SnrLimits::make(kSnrHigh, kSnrBelowBottom)));
    EXPECT_TRUE(isRefused(SnrLimits::make(kSnrLow, kSnrHigh)));
    EXPECT_TRUE(isRefused(SnrLimits::make(kSnrHigh, kSnrHigh)));
}

/// Multipath is "negated": XMAX below XMIN, both in 0..255 %.
// uses-cert: stamp GOLD C929-4325-2DA7-8B7B
TEST(FmAcfSettings, MultipathLimitsAreReversed)
{
    EXPECT_TRUE(MultipathLimits::make(kMultipathMax, kMultipathMin));
    EXPECT_TRUE(MultipathLimits::make(kMultipathBottom, kMultipathTop));
    EXPECT_TRUE(
        isRefused(MultipathLimits::make(kMultipathMin, kMultipathMax)));
    EXPECT_TRUE(
        isRefused(MultipathLimits::make(kMultipathMax, kMultipathMax)));
    EXPECT_TRUE(
        isRefused(MultipathLimits::make(kMultipathMax, kMultipathAboveTop)));
}

/// High byte XMAX, low byte XMIN, signed for RSSI and SNR.
// uses-cert: stamp GOLD 1775-B92B-D448-4FB6
TEST(FmAcfSettings, LimitsGiveXmaxHighAndXminLow)
{
    EXPECT_EQ(RssiLimits::make(kRssiHigh, kRssiLow)->code(), kRssiCode);
    EXPECT_EQ(SnrLimits::make(kSnrHigh, kSnrLow)->code(), kSnrCode);
    EXPECT_EQ(SnrLimits::make(kSnrSmall, kSnrBottom)->code(),
              kSnrNegativeCode);
    EXPECT_EQ(MultipathLimits::make(kMultipathMax, kMultipathMin)->code(),
              kMultipathCode);
}

/// The limits read back as they were given.
// uses-cert: stamp GOLD 477D-63DB-DC06-49C7
TEST(FmAcfSettings, LimitsKeepXmaxAndXmin)
{
    const auto limits = SnrLimits::make(kSnrHigh, kSnrLow);
    ASSERT_TRUE(limits);
    EXPECT_EQ(limits->xmax(), kSnrHigh);
    EXPECT_EQ(limits->xmin(), kSnrLow);
}

/// YMAX above YMIN, on the 100 Hz grid, 1 to 20 kHz.
// uses-cert: stamp GOLD 7212-AEE9-307E-8858
TEST(FmAcfSettings, HighCutRangeKeepsGridRangeAndOrder)
{
    using radio::HighCutRange;
    EXPECT_EQ(HighCutRange::make(kCutTop, kCutLow)->code(), kCutCode);
    EXPECT_EQ(HighCutRange::make(kCutLowestTop, kCutLowest)->code(),
              kCutLowestCode);
    EXPECT_TRUE(isRefused(HighCutRange::make(kCutLow, kCutBelowLowest)));
    EXPECT_TRUE(isRefused(HighCutRange::make(kCutAboveTop, kCutLow)));
    EXPECT_TRUE(isRefused(HighCutRange::make(kCutTop, kCutOffGrid)));
    EXPECT_TRUE(isRefused(HighCutRange::make(kCutLow, kCutTop)));
    EXPECT_TRUE(isRefused(HighCutRange::make(kCutLow, kCutLow)));
}

/// Soft mute and blend times are 16..65535 ms.
// uses-cert: stamp GOLD DFC2-A010-0B5B-9378
TEST(FmAcfSettings, SoftMuteAndBlendTimesStartAt16Ms)
{
    using SoftMute = radio::AcfTimes<AcfFeature::SoftMute>;
    using Blend = radio::AcfTimes<AcfFeature::Blend>;
    EXPECT_TRUE(SoftMute::make(kAttack, kTimeLongest));
    EXPECT_TRUE(Blend::make(kTimeLongest, kAttack));
    EXPECT_TRUE(isRefused(SoftMute::make(kTimeTooShort, kRelease)));
    EXPECT_TRUE(isRefused(Blend::make(kAttack, kTimeTooShort)));
    EXPECT_TRUE(isRefused(SoftMute::make(kAttack, kTimeTooLong)));
    EXPECT_TRUE(isRefused(Blend::make(kTimeTooLong, kRelease)));
}

/// High cut times are 1..65535 ms.
// uses-cert: stamp GOLD 3881-0E3A-D887-319F
TEST(FmAcfSettings, HighCutTimesStartAt1Ms)
{
    using HighCut = radio::AcfTimes<AcfFeature::HighCut>;
    EXPECT_TRUE(HighCut::make(kHighCutShortest, kTimeLongest));
    EXPECT_TRUE(isRefused(HighCut::make(kTimeZero, kRelease)));
    EXPECT_TRUE(isRefused(HighCut::make(kAttack, kTimeTooLong)));
}

/// The times read back as they were given.
// uses-cert: stamp GOLD E756-DE61-7230-E65C
TEST(FmAcfSettings, TimesKeepAttackAndRelease)
{
    const auto times =
        radio::AcfTimes<AcfFeature::Blend>::make(kAttack, kRelease);
    ASSERT_TRUE(times);
    EXPECT_EQ(times->attack(), kAttack);
    EXPECT_EQ(times->release(), kRelease);
}

/// Attenuation 0..31 dB, the least not above the most; the factory pair
/// 0 and 8 dB is 0x0008.
// uses-cert: stamp GOLD 0ED2-6933-4889-8B4A
TEST(FmAcfSettings, SoftMuteDepthKeepsRangeAndOrder)
{
    using radio::SoftMuteDepth;
    EXPECT_EQ(SoftMuteDepth::make(kAttenLeast, kAttenMost)->code(),
              kAttenCode);
    EXPECT_TRUE(SoftMuteDepth::make(kAttenMost, kAttenMost));
    EXPECT_TRUE(SoftMuteDepth::make(kAttenLeast, kAttenTop));
    EXPECT_TRUE(isRefused(SoftMuteDepth::make(kAttenAboveMost, kAttenMost)));
    EXPECT_TRUE(isRefused(SoftMuteDepth::make(kAttenLeast, kAttenAboveTop)));
    EXPECT_TRUE(
        isRefused(SoftMuteDepth::make(kAttenBelowBottom, kAttenMost)));
}
