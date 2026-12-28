// uses-cert: stamp-file GOLD E38F-472B-1BC0-A102
/// @file
/// Host tests of the pure part of the CTUN search.

#include <array>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "crystal_job_test_constants.hpp"
#include "radio/crystal_constants.hpp"
#include "radio/crystal_math.hpp"
#include "radio/trim_search.hpp"

namespace {

using radio::CrystalTrim;
using radio::TrimPoint;

/// A point of the search.
// uses-cert: stamp GOLD 99E9-4619-4443-FF3F
TrimPoint pointAt(std::uint8_t trim, std::int32_t ppm)
{
    return {*CrystalTrim::make(trim), core::Deviation<core::ppm>{ppm}};
}

/// The CTUN a search tries on a crystal whose error is ppm(trim).
template <typename Curve>
// uses-cert: stamp GOLD 0AD3-DBDC-FFAA-CDCF
std::vector<std::uint8_t> trialsOf(Curve ppm)
{
    radio::TrimSearch search(radio::TrimChoice::Search,
                             CrystalTrim::fixed(0));
    std::vector<std::uint8_t> tried;
    while (const auto trial = search.trial()) {
        tried.push_back(trial->value());
        search.note(core::Deviation<core::ppm>{ppm(trial->value())});
    }
    return tried;
}

}  // namespace

/// The limit of the winner is the spread of the datasheet, 50 ppm.
// uses-cert: stamp GOLD C0FF-B30B-E124-B26F
TEST(CrystalTrim, TheLimitIsTheSpreadOfTheDatasheet)
{
    EXPECT_EQ(radio::kTrimSearchLimit.value(), radio_test::kErrorWithin);
    EXPECT_EQ(radio::kTrimCandidates,
              std::size_t{radio::kCrystalTrimMax / radio::kCtunStep + 1});
}

/// The next CTUN is kCtunStep up, none past kCrystalTrimMax.
// uses-cert: stamp GOLD AB23-DE3F-B945-5AEE
TEST(CrystalTrim, StepsUpToTheTopOfTheRange)
{
    EXPECT_EQ(radio::nextTrim(CrystalTrim::fixed(0))->value(),
              radio::kCtunStep);
    EXPECT_FALSE(radio::nextTrim(
                     CrystalTrim::fixed(radio_test::kTrim60))
                     .has_value());
}

/// The search ends at a change of sign or at zero.
// uses-cert: stamp GOLD 17D3-A003-D9CC-51DD
TEST(CrystalTrim, EndsWhenTheErrorCrossesZero)
{
    const std::array crossing{
        pointAt(0, radio_test::kErrorBig),
        pointAt(radio_test::kTrim4, -radio_test::kErrorSmall)};
    const std::array zero{pointAt(0, 0)};
    const std::array closer{
        pointAt(0, radio_test::kErrorBig),
        pointAt(radio_test::kTrim4, radio_test::kErrorSmall)};
    EXPECT_TRUE(radio::trimSearchEnds(crossing));
    EXPECT_TRUE(radio::trimSearchEnds(zero));
    EXPECT_FALSE(radio::trimSearchEnds(closer));
}

/// The search ends when the error grows twice in a row, not once.
// uses-cert: stamp GOLD A592-13B3-6E3B-9A6D
TEST(CrystalTrim, EndsWhenTheErrorGrowsTwice)
{
    const std::array once{
        pointAt(0, -radio_test::kErrorSmall),
        pointAt(radio_test::kTrim4, -radio_test::kErrorBig)};
    const std::array twice{
        pointAt(0, -radio_test::kErrorSmall),
        pointAt(radio_test::kTrim4, -radio_test::kErrorBig),
        pointAt(radio_test::kTrim8, -radio_test::kErrorWithin)};
    EXPECT_FALSE(radio::trimSearchEnds(once));
    EXPECT_TRUE(radio::trimSearchEnds(twice));
    EXPECT_FALSE(radio::trimSearchEnds({}));
}

/// The winner has the smallest absolute error, the lowest CTUN on a tie.
// uses-cert: stamp GOLD D2D2-C011-0DD6-A785
TEST(CrystalTrim, TheWinnerIsTheClosestToZero)
{
    const std::array points{
        pointAt(0, radio_test::kErrorBig),
        pointAt(radio_test::kTrim4, radio_test::kErrorSmall),
        pointAt(radio_test::kTrim8, -radio_test::kErrorSmall)};
    EXPECT_EQ(radio::bestTrim(points)->value(), radio_test::kTrim4);
}

/// No winner past the spread, nor without points.
// uses-cert: stamp GOLD DB7E-8EFC-CFA9-436D
TEST(CrystalTrim, NoWinnerOutOfLimits)
{
    const std::array within{pointAt(0, -radio_test::kErrorWithin)};
    const std::array past{pointAt(0, -radio_test::kErrorPast)};
    EXPECT_TRUE(radio::bestTrim(within).has_value());
    EXPECT_EQ(radio::bestTrim(past).error(), radio::XtalError::OutOfLimits);
    EXPECT_EQ(radio::bestTrim({}).error(), radio::XtalError::OutOfLimits);
}

/// A crystal that runs low stops after two growths: 0, 4, 8.
// uses-cert: stamp GOLD A17B-5B54-8785-F162
TEST(CrystalTrim, ALowCrystalStopsAtTheThirdTrial)
{
    const auto tried = trialsOf([](std::uint8_t trim) {
        return -radio_test::kErrorBig - std::int32_t{trim};
    });
    EXPECT_EQ(tried, (std::vector<std::uint8_t>{0, radio_test::kTrim4,
                                                radio_test::kTrim8}));
}

/// An error that never crosses nor grows tries every CTUN up to 60.
// uses-cert: stamp GOLD 5176-0ACF-8DA1-CE50
TEST(CrystalTrim, ASearchThatNeverEndsStopsAtTheRange)
{
    const auto tried = trialsOf([](std::uint8_t trim) {
        return radio_test::kErrorPast + radio_test::kErrorPast - trim;
    });
    ASSERT_EQ(tried.size(), radio::kTrimCandidates);
    EXPECT_EQ(tried.back(), radio_test::kTrim60);
}

/// A search kept off tries nothing and wins with the CTUN in use.
// uses-cert: stamp GOLD 5C3E-A9CF-7384-AB97
TEST(CrystalTrim, AKeptSearchWinsWithTheTrimInUse)
{
    const radio::TrimSearch search(radio::TrimChoice::Keep,
                                   CrystalTrim::fixed(radio_test::kTrim8));
    EXPECT_FALSE(search.trial().has_value());
    EXPECT_EQ(search.winner()->value(), radio_test::kTrim8);
    EXPECT_TRUE(search.points().empty());
}
