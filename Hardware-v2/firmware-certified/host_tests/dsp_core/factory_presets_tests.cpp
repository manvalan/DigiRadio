// uses-cert: stamp-file GOLD B310-0B1E-DCF6-70E0
/// @file
/// Host tests of the factory presets of the equalizer.

#include <cstddef>

#include <gtest/gtest.h>

#include "dsp/factory_presets.hpp"
#include "preset_test_constants.hpp"

namespace {

/// Checks one band against the table.
// uses-cert: stamp GOLD B6A9-BC44-608E-0016
void expectBand(const dsp::CurveBand& band, std::int32_t centre,
                std::int32_t gain)
{
    EXPECT_EQ(band.type, dsp::CurveBandType::Peak);
    EXPECT_EQ(band.frequency.value().value(), centre);
    EXPECT_EQ(band.quality, *core::QFactor::make(dsp::test::kOctaveQ));
    EXPECT_EQ(band.gain.value().value(), gain);
}

}  // namespace

/// Every preset is ten peaks at the ISO centres with the gains of the table.
// uses-cert: stamp GOLD 3F1B-260E-CECF-4EC9
TEST(FactoryPresets, FollowTheTableOfTheProgram)
{
    for (const auto& row : dsp::test::kFactoryRows) {
        SCOPED_TRACE(row.name);
        const auto curve = dsp::factoryCurve(row.preset);
        for (std::size_t stage = 0; stage < row.gains.size(); ++stage) {
            expectBand(curve.bands()[stage], dsp::test::kIsoCentres[stage],
                       row.gains[stage]);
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
