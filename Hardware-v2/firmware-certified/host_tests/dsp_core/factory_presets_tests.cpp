// uses-cert: stamp-file GOLD 88E0-70F4-0ECE-18BA
/// @file
/// Host tests of the factory presets of the equalizer.

#include <cstddef>

#include <gtest/gtest.h>

#include "dsp/factory_presets.hpp"
#include "preset_test_constants.hpp"

namespace {

/// Checks one band against the table.
// uses-cert: stamp GOLD CF02-5B17-5B08-F3CE
void expectBand(const dsp::CurveBand& band, std::size_t stage,
                std::int32_t gain)
{
    EXPECT_EQ(band.type, dsp::test::kFactoryBandShapes[stage]);
    EXPECT_EQ(band.frequency.value().value(),
              dsp::test::kIsoCentres[stage]);
    EXPECT_EQ(band.quality, *core::QFactor::make(dsp::test::kOctaveQ));
    EXPECT_EQ(band.gain.value().value(), gain);
}

}  // namespace

/// Every preset is a low shelf, eight peaks and a high shelf at the ISO
/// centres with the gains of the table.
// uses-cert: stamp GOLD 4E35-793F-6F47-D364
TEST(FactoryPresets, FollowTheTableOfTheProgram)
{
    for (const auto& row : dsp::test::kFactoryRows) {
        SCOPED_TRACE(row.name);
        const auto curve = dsp::factoryCurve(row.preset);
        for (std::size_t stage = 0; stage < row.gains.size(); ++stage) {
            expectBand(curve.bands()[stage], stage, row.gains[stage]);
        }
    }
}

/// Each preset carries its fixed name and its curve.
// uses-cert: stamp GOLD EF18-9AA7-1DBA-DF0A
TEST(FactoryPresets, CarryTheirNames)
{
    for (const auto& row : dsp::test::kFactoryRows) {
        const auto preset = dsp::factoryPreset(row.preset);
        EXPECT_EQ(preset.name.view(), row.name);
        EXPECT_EQ(preset.curve, dsp::factoryCurve(row.preset));
    }
}
