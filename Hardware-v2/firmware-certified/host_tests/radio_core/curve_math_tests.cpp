// uses-cert: stamp-file GOLD 286A-CD82-4C76-942E
/// @file
/// Host tests of the curve of the antenna: the best capacitor of a
/// channel, the line of the channels and its limits.

#include <array>
#include <cstdlib>
#include <span>
#include <vector>

#include <gtest/gtest.h>

#include "curve_test_constants.hpp"
#include "radio/curve_math.hpp"

namespace {

using radio::CurveError;

/// The points of one channel from the steps of a curve.
template <std::size_t N>
// uses-cert: stamp GOLD 81B5-1D4F-ABDE-62AE
std::vector<radio::CurvePoint> pointsOf(
    std::size_t channel, const std::array<radio_test::CurveStep, N>& steps)
{
    std::vector<radio::CurvePoint> points;
    for (const radio_test::CurveStep& step : steps) {
        points.push_back({*radio::DabChannel::fromIndex(channel),
                          *radio::AntennaCapacitor::make(step.capacitor),
                          radio::FineRssi{step.q8}});
    }
    return points;
}

/// The bests of the channels, each with its capacitor.
// uses-cert: stamp GOLD 36E2-82E3-5796-81F2
radio::CurveBests bestsOf(
    std::span<const std::pair<std::size_t, std::uint16_t>> picks)
{
    radio::CurveBests bests;
    for (const auto& [channel, capacitor] : picks) {
        static_cast<void>(
            bests.append({*radio::DabChannel::fromIndex(channel),
                          *radio::AntennaCapacitor::make(capacitor)}));
    }
    return bests;
}

/// The two wide channels of the board 1 trial, best at 12 and 6.
// uses-cert: stamp GOLD 0906-0373-9C69-2544
radio::CurveBests wideBests()
{
    const std::array<std::pair<std::size_t, std::uint16_t>, 2> picks{{
        {radio_test::kChannel6D, radio_test::kBest6D},
        {radio_test::kChannel12A, radio_test::kBest12A}}};
    return bestsOf(picks);
}

/// The bests of board 1 at Massa: 10C, 10D and 12A, all near.
// uses-cert: stamp GOLD CFCE-58AD-AB3F-D7E9
radio::CurveBests nearBests()
{
    const std::array<std::pair<std::size_t, std::uint16_t>,
                     radio_test::kThreeChannels>
        picks{{
        {radio_test::kChannel10C, radio_test::kNear10C},
        {radio_test::kChannel10D, radio_test::kNear10D},
        {radio_test::kChannel12A, radio_test::kNear12A}}};
    return bestsOf(picks);
}

/// The points of the channels, each with the same curve.
template <std::size_t N>
// uses-cert: stamp GOLD 6A54-529B-774D-6100
std::vector<radio::CurvePoint> pointsOfAll(
    std::span<const std::size_t> channels,
    const std::array<radio_test::CurveStep, N>& steps)
{
    std::vector<radio::CurvePoint> points;
    for (const std::size_t channel : channels) {
        const auto more = pointsOf(channel, steps);
        points.insert(points.end(), more.begin(), more.end());
    }
    return points;
}

/// The capacitor the line gives on a channel, rounded.
// uses-cert: stamp GOLD 1CFB-E156-AB44-6C0D
std::int32_t readBack(radio::VaractorCodes codes, std::size_t channel)
{
    return radio::capacitorAt(
        codes, radio::DabChannel::fromIndex(channel)->frequency());
}

}  // namespace

/// A flat top gives its centre, not its first maximum.
// uses-cert: stamp GOLD F2BD-91F0-91DC-0083
TEST(BestCapacitor, TakesTheCentreOfAFlatTop)
{
    const auto points =
        pointsOf(radio_test::kChannel10C, radio_test::kFlatTopCurve);
    const auto best = radio::bestCapacitor(points);
    ASSERT_TRUE(best.has_value());
    EXPECT_EQ(best->chipValue(), radio_test::kFlatTopCentre);
}

/// A maximum right of points still on the top: the top reaches left of
/// the first maximum too.
// uses-cert: stamp GOLD 02A7-DF6B-3124-9090
TEST(BestCapacitor, TakesTheTopOnBothSidesOfTheMaximum)
{
    const auto points =
        pointsOf(radio_test::kChannel10C, radio_test::kLeftTopCurve);
    EXPECT_EQ(radio::bestCapacitor(points)->chipValue(),
              radio_test::kLeftTopCentre);
}

/// A point exactly kCurvePlateau below the maximum is on the top.
// uses-cert: stamp GOLD 4FD6-372B-B51B-1E26
TEST(BestCapacitor, KeepsAPointAtTheEdgeOfTheTop)
{
    const auto points =
        pointsOf(radio_test::kChannel10C, radio_test::kEdgeTopCurve);
    EXPECT_EQ(radio::bestCapacitor(points)->chipValue(),
              radio_test::kEdgeTopCentre);
}

/// One clear peak gives the peak.
// uses-cert: stamp GOLD 2982-6BC6-DA3E-A7BD
TEST(BestCapacitor, TakesASinglePeak)
{
    const auto points =
        pointsOf(radio_test::kChannel10C, radio_test::kPeakCurve);
    EXPECT_EQ(radio::bestCapacitor(points)->chipValue(),
              radio_test::kPeakCapacitor);
}

/// Less than kCurveMinRise from bottom to top is noise.
// uses-cert: stamp GOLD E1CC-9719-C964-AD9D
TEST(BestCapacitor, RefusesACurveThatDoesNotRise)
{
    const auto points =
        pointsOf(radio_test::kChannel10C, radio_test::kFlatCurve);
    EXPECT_EQ(radio::bestCapacitor(points).error(), CurveError::FlatCurve);
}

/// Two wide channels give the line through their bests.
// uses-cert: stamp GOLD 0039-B496-BA99-B665
TEST(FitLine, JoinsTwoWideChannels)
{
    const auto codes = radio::fitLine(wideBests());
    ASSERT_TRUE(codes.has_value());
    EXPECT_EQ(codes->slope, radio_test::kWideSlope);
    EXPECT_EQ(codes->intercept, radio_test::kWideIntercept);
    EXPECT_LE(std::abs(readBack(*codes, radio_test::kChannel6D) -
                       radio_test::kBest6D),
              radio_test::kReadBackTolerance);
    EXPECT_LE(std::abs(readBack(*codes, radio_test::kChannel12A) -
                       radio_test::kBest12A),
              radio_test::kReadBackTolerance);
}

/// 10C and 10D are 1.7 MHz apart: no slope from them.
// uses-cert: stamp GOLD AFA7-2E4E-4407-6D8A
TEST(FitLine, RefusesChannelsTooClose)
{
    const std::array<std::pair<std::size_t, std::uint16_t>, 2> picks{{
        {radio_test::kChannel10C, radio_test::kBest6D},
        {radio_test::kChannel10D, radio_test::kBest12A}}};
    EXPECT_EQ(radio::fitLine(bestsOf(picks)).error(),
              CurveError::NarrowSpan);
}

/// One channel gives no line.
// uses-cert: stamp GOLD 544E-2209-5434-C729
TEST(FitLine, RefusesASingleChannel)
{
    const std::array<std::pair<std::size_t, std::uint16_t>, 1> picks{{
        {radio_test::kChannel6D, radio_test::kBest6D}}};
    EXPECT_EQ(radio::fitLine(bestsOf(picks)).error(),
              CurveError::TooFewChannels);
}

/// A line that leaves 1-128 somewhere in Band III is refused.
// uses-cert: stamp GOLD 6969-0EF8-1A51-E338
TEST(CheckLine, RefusesALineOutOfTheCapacitor)
{
    const std::array<std::pair<std::size_t, std::uint16_t>, 2> picks{{
        {radio_test::kChannel6D, radio_test::kSteep6D},
        {radio_test::kChannel12A, radio_test::kSteep12A}}};
    const auto bests = bestsOf(picks);
    const auto codes = radio::fitLine(bests);
    ASSERT_TRUE(codes.has_value());
    EXPECT_FALSE(radio::fitsTheBand(*codes));
    EXPECT_EQ(radio::checkLine(*codes, bests).error(),
              CurveError::OutOfLimits);
}

/// A line inside 1-128 at 5A that leaves it at 13F does not fit the band.
// uses-cert: stamp GOLD 608A-5457-EB2B-6285
TEST(CheckLine, RefusesALineOutAtTheTopOfTheBand)
{
    const radio::VaractorCodes codes{radio_test::kHighOutSlope,
                                     radio_test::kHighOutIntercept};
    EXPECT_EQ(readBack(codes, radio_test::kChannel5A),
              radio_test::kHighOutAt5A);
    EXPECT_EQ(readBack(codes, radio_test::kChannel13F),
              radio_test::kHighOutAt13F);
    EXPECT_FALSE(radio::fitsTheBand(codes));
}

/// A channel far from the line of the others is refused.
// uses-cert: stamp GOLD 9BB1-185C-CBB6-58B8
TEST(CheckLine, RefusesAPointFarFromTheLine)
{
    const std::array<std::pair<std::size_t, std::uint16_t>,
                     radio_test::kThreeChannels>
        picks{{
        {radio_test::kChannel6D, radio_test::kBest6D},
        {radio_test::kChannel10C, radio_test::kFar10C},
        {radio_test::kChannel12A, radio_test::kBest12A}}};
    const auto bests = bestsOf(picks);
    const auto codes = radio::fitLine(bests);
    ASSERT_TRUE(codes.has_value());
    EXPECT_TRUE(radio::fitsTheBand(*codes));
    EXPECT_EQ(radio::checkLine(*codes, bests).error(),
              CurveError::OutOfLimits);
}

/// The whole proposal from the points of two channels.
// uses-cert: stamp GOLD 97EB-41CF-0CDA-24E6
TEST(ProposeLine, GivesTheLineOfTheBestsOfTheCurves)
{
    auto points = pointsOf(radio_test::kChannel6D, radio_test::kPeakCurve);
    const auto second =
        pointsOf(radio_test::kChannel12A, radio_test::kHighPeakCurve);
    points.insert(points.end(), second.begin(), second.end());
    const auto fit = radio::proposeLine(points);
    ASSERT_TRUE(fit.has_value());
    ASSERT_EQ(fit->best.size(), radio_test::kWideBestCount);
    EXPECT_EQ(fit->best.at(0).capacitor.chipValue(),
              radio_test::kPeakCapacitor);
    EXPECT_EQ(fit->best.at(1).capacitor.chipValue(),
              radio_test::kHighPeakCapacitor);
    EXPECT_EQ(fit->kind, radio::CurveKind::Line);
}

/// Channels that are all noise give FlatCurve, nothing at all too few.
// uses-cert: stamp GOLD 07FD-1F4D-04BA-C94F
TEST(ProposeLine, TellsNoiseFromNothing)
{
    const auto noise =
        pointsOf(radio_test::kChannel6D, radio_test::kFlatCurve);
    EXPECT_EQ(radio::proposeLine(noise).error(), CurveError::FlatCurve);
    EXPECT_EQ(radio::proposeLine({}).error(), CurveError::TooFewChannels);
}

/// Q11i: channels too close for a slope give VARM 0 and the mean of their
/// bests.
// uses-cert: stamp GOLD 3F1F-4BDE-7ED5-25F5
TEST(FitOffset, TakesTheMeanOfTheBests)
{
    const auto codes = radio::fitOffset(nearBests());
    ASSERT_TRUE(codes.has_value());
    EXPECT_EQ(*codes, (radio::VaractorCodes{0, radio_test::kNearIntercept}));
    EXPECT_TRUE(radio::checkLine(*codes, nearBests()).has_value());
}

/// A mean half way between two steps goes to the upper one.
// uses-cert: stamp GOLD 7AE1-DF82-A805-2185
TEST(FitOffset, RoundsAHalfUp)
{
    const std::array<std::pair<std::size_t, std::uint16_t>, 2> picks{{
        {radio_test::kChannel10C, radio_test::kNear10C},
        {radio_test::kChannel10D, radio_test::kHalf10D}}};
    EXPECT_EQ(radio::fitOffset(bestsOf(picks))->intercept,
              radio_test::kHalfIntercept);
}

/// One channel gives no offset either.
// uses-cert: stamp GOLD 95C1-D4E8-5259-FD3F
TEST(FitOffset, RefusesASingleChannel)
{
    const std::array<std::pair<std::size_t, std::uint16_t>, 1> picks{{
        {radio_test::kChannel10C, radio_test::kNear10C}}};
    EXPECT_EQ(radio::fitOffset(bestsOf(picks)).error(),
              CurveError::TooFewChannels);
}

/// Three near channels on the flat top of board 1 give the offset.
// uses-cert: stamp GOLD B04D-8DE6-2CA7-4B1F
TEST(ProposeLine, GivesAnOffsetForNearChannels)
{
    const std::array<std::size_t, radio_test::kThreeChannels> channels{
        radio_test::kChannel10C, radio_test::kChannel10D,
        radio_test::kChannel12A};
    const auto fit = radio::proposeLine(
        pointsOfAll(channels, radio_test::kFlatTopCurve));
    ASSERT_TRUE(fit.has_value());
    EXPECT_EQ(fit->kind, radio::CurveKind::Offset);
    EXPECT_EQ(fit->codes,
              (radio::VaractorCodes{0, radio_test::kFlatTopIntercept}));
    EXPECT_EQ(fit->best.size(), radio_test::kThreeChannels);
}

/// 10C best at 40 and 12A at 60: VARB 50 is 10 steps from each, past the
/// residual of 8.
// uses-cert: stamp GOLD 120F-FA53-4AF9-13B7
TEST(ProposeLine, RefusesAnOffsetFarFromAChannel)
{
    auto points = pointsOf(radio_test::kChannel10C, radio_test::kPeakCurve);
    const auto second =
        pointsOf(radio_test::kChannel12A, radio_test::kHighPeakCurve);
    points.insert(points.end(), second.begin(), second.end());
    EXPECT_EQ(radio::proposeLine(points).error(), CurveError::OutOfLimits);
}

/// One channel above the noise and one of noise give no offset.
// uses-cert: stamp GOLD 42A8-660F-16D8-E120
TEST(ProposeLine, GivesNoOffsetForASingleValidChannel)
{
    auto points =
        pointsOf(radio_test::kChannel10C, radio_test::kFlatTopCurve);
    const auto noise =
        pointsOf(radio_test::kChannel10D, radio_test::kFlatCurve);
    points.insert(points.end(), noise.begin(), noise.end());
    EXPECT_EQ(radio::proposeLine(points).error(),
              CurveError::TooFewChannels);
}
