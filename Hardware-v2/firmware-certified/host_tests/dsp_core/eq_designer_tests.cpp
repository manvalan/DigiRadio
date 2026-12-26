// uses-cert: stamp-file GOLD C012-B3F5-B6CA-1AEB
/// @file
/// Host tests of the filters of the curve bands, by their response.

#include <gtest/gtest.h>

#include "biquad_response.hpp"
#include "dsp/eq_curve_constants.hpp"
#include "dsp/eq_designer.hpp"
#include "dsp/eq_words.hpp"
#include "dsp/factory_presets.hpp"
#include "eq_curve_test_values.hpp"
#include "eq_designer_test_constants.hpp"

namespace {

using dsp::CurveBandType;
using dsp::test::magnitudeDb;

/// The filter of a band of that shape.
// uses-cert: stamp GOLD B456-257A-72C4-56BD
dsp::Biquad filterOf(CurveBandType type, core::Frequency<core::Hz> corner,
                     double quality, core::Level<core::ddB> gain)
{
    const dsp::CurveBand band{type, core::EqFrequency::make(corner).value(),
                              core::QFactor::make(quality).value(),
                              core::EqGain::make(gain).value()};
    return dsp::designBand(band, dsp::kCurveSampleRate);
}

/// The level in dB of a gain in tenths.
// uses-cert: stamp GOLD 20CD-5C66-F57F-E2D9
double inDb(core::Level<core::ddB> gain)
{
    return static_cast<double>(gain.value()) / core::ddB::Scale::den;
}

/// Checks the response at one point.
// uses-cert: stamp GOLD D28E-899B-1325-92D6
void expectDb(const dsp::Biquad& filter, double hertz, double decibels)
{
    EXPECT_NEAR(magnitudeDb(filter, hertz), decibels,
                dsp::test::kResponseToleranceDb)
        << hertz << " Hz";
}

/// A pass or notch band with the flattest Q and that gain.
// uses-cert: stamp GOLD 9CDD-F7E7-C9B8-E8EF
dsp::Biquad cornerFilter(CurveBandType type, core::Level<core::ddB> gain)
{
    return filterOf(type, dsp::test::kCorner, dsp::test::kButterworthQ,
                    gain);
}

}  // namespace

/// A peak has its gain at the centre and leaves the far sides alone.
// uses-cert: stamp GOLD 2AF4-52F8-07B4-CE57
TEST(EqDesigner, PeakHasItsGainAtTheCentre)
{
    for (const auto gain :
         {dsp::test::kShapeBoost, dsp::test::kShapeCut}) {
        const auto peak =
            filterOf(CurveBandType::Peak, dsp::test::kPeakCentre,
                     dsp::test::kBandQ, gain);
        expectDb(peak, dsp::test::kPeakCentre.value(), inDb(gain));
        expectDb(peak, dsp::test::kFarBelowPeakHz, 0);
        expectDb(peak, dsp::test::kFarAbovePeakHz, 0);
    }
}

/// A low shelf moves what is below its corner, half of it at the corner.
// uses-cert: stamp GOLD 831C-D7AB-7BEE-B77F
TEST(EqDesigner, LowShelfMovesTheBottom)
{
    for (const auto gain :
         {dsp::test::kShapeBoost, dsp::test::kShapeCut}) {
        const auto shelf = cornerFilter(CurveBandType::LowShelf, gain);
        expectDb(shelf, dsp::test::kWellBelowHz, inDb(gain));
        expectDb(shelf, dsp::test::kCorner.value(), inDb(gain) / 2);
        expectDb(shelf, dsp::test::kWellAboveHz, 0);
    }
}

/// A high shelf moves what is above its corner, half of it at the corner.
// uses-cert: stamp GOLD 791A-E3E7-00A3-A523
TEST(EqDesigner, HighShelfMovesTheTop)
{
    for (const auto gain :
         {dsp::test::kShapeBoost, dsp::test::kShapeCut}) {
        const auto shelf = cornerFilter(CurveBandType::HighShelf, gain);
        expectDb(shelf, dsp::test::kWellAboveHz, inDb(gain));
        expectDb(shelf, dsp::test::kCorner.value(), inDb(gain) / 2);
        expectDb(shelf, dsp::test::kWellBelowHz, 0);
    }
}

/// A low-pass is 3 dB down at the corner and falls above it.
// uses-cert: stamp GOLD 162F-70A6-22BF-62F6
TEST(EqDesigner, LowPassCutsTheTop)
{
    const auto pass =
        cornerFilter(CurveBandType::LowPass, dsp::test::kFlatGain);
    expectDb(pass, dsp::test::kWellBelowHz, 0);
    expectDb(pass, dsp::test::kCorner.value(), dsp::test::kCornerDb);
    EXPECT_LT(magnitudeDb(pass, dsp::test::kDecadeAboveHz),
              dsp::test::kStopDb);
}

/// A high-pass is 3 dB down at the corner and falls below it.
// uses-cert: stamp GOLD 8EB5-A4DC-7D4F-9A6C
TEST(EqDesigner, HighPassCutsTheBottom)
{
    const auto pass =
        cornerFilter(CurveBandType::HighPass, dsp::test::kFlatGain);
    expectDb(pass, dsp::test::kWellAboveHz, 0);
    expectDb(pass, dsp::test::kCorner.value(), dsp::test::kCornerDb);
    EXPECT_LT(magnitudeDb(pass, dsp::test::kDecadeBelowHz),
              dsp::test::kStopDb);
}

/// A notch takes its centre away and leaves the far sides alone.
// uses-cert: stamp GOLD 4176-5A62-266E-47E0
TEST(EqDesigner, NotchRemovesItsCentre)
{
    const auto notch =
        cornerFilter(CurveBandType::Notch, dsp::test::kFlatGain);
    EXPECT_LT(magnitudeDb(notch, dsp::test::kCorner.value()),
              dsp::test::kNotchDb);
    expectDb(notch, dsp::test::kWellBelowHz, 0);
    expectDb(notch, dsp::test::kWellAboveHz, 0);
}

/// The shapes without a gain design the same filter whatever it says.
// uses-cert: stamp GOLD 9998-BD7B-71A0-7486
TEST(EqDesigner, PassesAndNotchIgnoreTheGain)
{
    for (const auto type : {CurveBandType::HighPass, CurveBandType::LowPass,
                            CurveBandType::Notch}) {
        const auto flat = cornerFilter(type, dsp::test::kFlatGain);
        const auto raised = cornerFilter(type, dsp::test::kShapeBoost);
        for (const double hertz : dsp::test::kSweepHz) {
            EXPECT_EQ(magnitudeDb(raised, hertz), magnitudeDb(flat, hertz));
        }
    }
}

/// Ten flat bands change nothing anywhere, whatever the shape of the gain.
// uses-cert: stamp GOLD 1C59-260B-3D29-60FF
TEST(EqDesigner, AFlatCurveIsFlat)
{
    for (const auto& filter : dsp::designCurve(dsp::test::flatCurve())) {
        for (const double hertz : dsp::test::kSweepHz) {
            EXPECT_NEAR(magnitudeDb(filter, hertz), 0,
                        dsp::test::kFlatToleranceDb);
        }
    }
}

/// The filters come in the order of the bands.
// uses-cert: stamp GOLD 2664-D9FD-CC57-386D
TEST(EqDesigner, DesignsTheStagesInOrder)
{
    const auto shelf = dsp::test::bandOf(CurveBandType::LowShelf,
                                         dsp::test::kShapeBoost);
    const auto curve = dsp::test::flatCurve().withBand(
        dsp::test::stageAt(dsp::test::kLastStage), shelf);
    const auto filters = dsp::designCurve(curve);
    EXPECT_EQ(filters.back().b0,
              dsp::designBand(shelf, dsp::kCurveSampleRate).b0);
    EXPECT_EQ(filters.front().b0, 1);
}

/// Every factory preset gives ten filters the words of the chip can hold
/// with both poles inside the unit circle.
// uses-cert: stamp GOLD E60E-2587-6B95-274F
TEST(EqDesigner, EveryFactoryPresetIsStable)
{
    for (const auto preset : dsp::test::kEveryPreset) {
        for (const auto& filter :
             dsp::designCurve(dsp::factoryCurve(preset))) {
            EXPECT_TRUE(dsp::eqWords(filter));
        }
    }
}
