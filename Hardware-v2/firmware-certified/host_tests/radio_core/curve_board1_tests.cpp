// uses-cert: stamp-file GOLD 086E-70F8-E04E-BE28
/// @file
/// Host tests of the antenna curve on what board 1 measured on 29/12
/// (plan curva-antenna-correzioni: C1, and the plateau of C5).

#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "curve_board1_constants.hpp"
#include "curve_points.hpp"
#include "radio/curve_math.hpp"
#include "radio/varactor_line.hpp"

namespace {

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
// uses-cert: stamp GOLD 0784-5F4F-E2D6-1901
TEST(Board1On29December, HasTheBestsOfItsPlateaus)
{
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

/// Board 1 on 29/12 gives its free line: it fits the band, so it is not
/// pinned, and every best is within the residual.
// uses-cert: stamp GOLD 4655-CC85-17B6-D098
TEST(Board1On29December, GivesItsFreeLine)
{
    const std::array<std::pair<std::size_t, std::uint16_t>,
                     radio_test::kFourChannels>
        picks{{{radio_test::kChannel6D, radio_test::k29DecBest6D},
               {radio_test::kChannel10C, radio_test::k29DecBest10C},
               {radio_test::kChannel10D, radio_test::k29DecBest10D},
               {radio_test::kChannel12A, radio_test::k29DecBest12A}}};
    const auto bests = bestsOf(picks);
    const radio::VaractorCodes line{radio_test::k29DecSlope,
                                    radio_test::k29DecIntercept};
    EXPECT_EQ(radio::fitLine(bests), line);
    EXPECT_TRUE(radio::fitsTheBand(line));
    EXPECT_TRUE(radio::checkLine(line, bests).has_value());
    const auto fit = radio::proposeLine(pointsOf29December());
    ASSERT_TRUE(fit.has_value());
    EXPECT_EQ(fit->codes, line);
    EXPECT_EQ(fit->kind, radio::CurveKind::Line);
}

/// The factory line is the line of board 1 on 29/12 (C5).
// uses-cert: stamp GOLD 8491-6B8F-1F9F-6B5E
TEST(Board1On29December, IsTheFactoryLine)
{
    const auto fit = radio::proposeLine(pointsOf29December());
    ASSERT_TRUE(fit.has_value());
    EXPECT_EQ(fit->codes, radio::VaractorLine::factory().codes());
}
