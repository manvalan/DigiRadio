// uses-cert: stamp-file GOLD 085B-4A2C-7345-C416
/// @file
/// Host tests of the curve of the v6 equalizer.

#include <gtest/gtest.h>

#include "dsp/eq_curve.hpp"
#include "eq_curve_test_values.hpp"

namespace {

using dsp::CurveBandType;
using dsp::test::bandOf;
using dsp::test::flatCurve;
using dsp::test::stageAt;

}  // namespace

/// Another band goes in its stage only, and the curve it came from stays.
// uses-cert: stamp GOLD B695-02E7-4E5F-816B
TEST(EqCurve, WithBandChangesOneStage)
{
    const auto flat = flatCurve();
    const auto raised =
        bandOf(CurveBandType::LowShelf, dsp::test::kSmallBoost);
    const auto changed =
        flat.withBand(stageAt(dsp::test::kLastStage), raised);
    EXPECT_EQ(changed.band(stageAt(dsp::test::kLastStage)), raised);
    EXPECT_EQ(changed.band(stageAt(dsp::test::kFirstStage)),
              flat.band(stageAt(dsp::test::kFirstStage)));
    EXPECT_NE(changed, flat);
    EXPECT_EQ(flat, flatCurve());
}
