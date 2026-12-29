// uses-cert: stamp-file GOLD 310A-D4F1-6201-DEA5
/// @file
/// Host tests of the antenna curve on what board 1 measured on 29/12
/// (characterization: plan curva-antenna-correzioni, C1).

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "curve_board1_constants.hpp"
#include "curve_points.hpp"
#include "radio/curve_math.hpp"

namespace {

using radio::CurveError;
using radio_test::bestsOf;
using radio_test::pointsOf;

/// The points board 1 measured on 29/12, channel after channel.
// uses-cert: stamp GOLD 6BFB-FD43-7A2A-3EEA
std::vector<radio::CurvePoint> pointsOf29December()
{
    auto points = pointsOf(radio_test::kChannel6D, radio_test::k29Dec6D);
    for (const auto& more :
         {pointsOf(radio_test::kChannel10C, radio_test::k29Dec10C),
          pointsOf(radio_test::kChannel10D, radio_test::k29Dec10D),
          pointsOf(radio_test::kChannel12A, radio_test::k29Dec12A)}) {
        points.insert(points.end(), more.begin(), more.end());
    }
    return points;
}

}  // namespace

/// Board 1 on 29/12, characterized: the bests of its four curves.
// uses-cert: stamp GOLD F3B1-97A9-AE73-495A
TEST(Board1On29December, HasTheBestsOfItsPlateaus)
{
    const auto fit = radio::proposeLine(pointsOf29December());
    ASSERT_FALSE(fit.has_value());
    EXPECT_EQ(radio::bestCapacitor(pointsOf(radio_test::kChannel6D,
                                            radio_test::k29Dec6D))
                  ->chipValue(),
              radio_test::k29DecBest6D);
    EXPECT_EQ(radio::bestCapacitor(pointsOf(radio_test::kChannel10C,
                                            radio_test::k29Dec10C))
                  ->chipValue(),
              radio_test::k29DecBest10C);
    EXPECT_EQ(radio::bestCapacitor(pointsOf(radio_test::kChannel10D,
                                            radio_test::k29Dec10D))
                  ->chipValue(),
              radio_test::k29DecBest10D);
    EXPECT_EQ(radio::bestCapacitor(pointsOf(radio_test::kChannel12A,
                                            radio_test::k29Dec12A))
                  ->chipValue(),
              radio_test::k29DecBest12A);
}

/// Board 1 on 29/12 is out_of_limits for the residual of 10D, not for the
/// band: its free line fits 5A to 13F, so it is not pinned.
// uses-cert: stamp GOLD 8241-A383-FA0E-DE7A
TEST(Board1On29December, IsOutOfLimitsForTheResidual)
{
    const std::array<std::pair<std::size_t, std::uint16_t>,
                     radio_test::kFourChannels>
        picks{{{radio_test::kChannel6D, radio_test::k29DecBest6D},
               {radio_test::kChannel10C, radio_test::k29DecBest10C},
               {radio_test::kChannel10D, radio_test::k29DecBest10D},
               {radio_test::kChannel12A, radio_test::k29DecBest12A}}};
    const auto bests = bestsOf(picks);
    const auto codes = radio::fitLine(bests);
    ASSERT_TRUE(codes.has_value());
    EXPECT_EQ(*codes, (radio::VaractorCodes{radio_test::k29DecSlope,
                                            radio_test::k29DecIntercept}));
    EXPECT_TRUE(radio::fitsTheBand(*codes));
    EXPECT_EQ(radio::checkLine(*codes, bests).error(),
              CurveError::OutOfLimits);
    EXPECT_EQ(radio::proposeLine(pointsOf29December()).error(),
              CurveError::OutOfLimits);
}
