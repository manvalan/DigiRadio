// uses-cert: stamp-file GOLD 03B6-D374-4792-0E43
/// @file
/// Host tests of the preset names and of the book of presets.

#include <gtest/gtest.h>

#include "dsp/factory_presets.hpp"
#include "dsp/preset_book.hpp"
#include "preset_test_constants.hpp"

namespace {

using dsp::FactoryPreset;
using dsp::PresetError;
using dsp::PresetName;

/// The user preset of that slot.
// uses-cert: stamp GOLD 0FA9-CCE2-E4EA-8E75
dsp::PresetId slot(std::uint8_t number)
{
    return dsp::UserPresetSlot::make(number).value();
}

/// A user preset with that name and the curve of a factory one.
// uses-cert: stamp GOLD 8202-1143-E2EA-B737
dsp::EqPreset named(std::string_view name, FactoryPreset curve)
{
    return {PresetName::make(name).value(), dsp::factoryCurve(curve)};
}

}  // namespace

/// From one byte to the longest, and kept as written.
// uses-cert: stamp GOLD 494A-B487-A1ED-3B7C
TEST(EqPresetName, KeepsItsLength)
{
    for (const auto text :
         {dsp::test::kShortestName, dsp::test::kLongestName}) {
        const auto name = PresetName::make(text);
        ASSERT_TRUE(name);
        EXPECT_EQ(name->view(), text);
    }
}

/// Empty and too long texts make no name.
// uses-cert: stamp GOLD EBCE-B62E-B01B-6BE4
TEST(EqPresetName, RefusesOtherLengths)
{
    EXPECT_EQ(PresetName::make(dsp::test::kEmptyName).error(),
              core::RangeError::BelowMin);
    EXPECT_EQ(PresetName::make(dsp::test::kTooLongName).error(),
              core::RangeError::AboveMax);
}

/// The user has the slots from the first to the last.
// uses-cert: stamp GOLD 15C1-0340-600B-B007
TEST(EqUserPresetSlot, IsBounded)
{
    EXPECT_TRUE(dsp::UserPresetSlot::make(dsp::test::kLastSlot));
    EXPECT_FALSE(dsp::UserPresetSlot::make(dsp::test::kSlotBeyond));
}

/// A new book has the factory presets and empty user slots.
// uses-cert: stamp GOLD 48EE-41AC-0873-97D7
TEST(PresetBook, StartsWithTheFactoryOnesOnly)
{
    const dsp::PresetBook book;
    EXPECT_EQ(book.find(FactoryPreset::Rock).value(),
              dsp::factoryPreset(FactoryPreset::Rock));
    EXPECT_EQ(book.find(slot(dsp::test::kFirstSlot)).error(),
              PresetError::UnknownPreset);
}

/// A stored preset is found in its slot, and the latest one wins.
// uses-cert: stamp GOLD FEB4-9F75-357C-F255
TEST(PresetBook, KeepsWhatTheUserStores)
{
    dsp::PresetBook book;
    const auto mine = slot(dsp::test::kLastSlot);
    const auto first = named(dsp::test::kMyName, FactoryPreset::Jazz);
    const auto second = named(dsp::test::kOtherName, FactoryPreset::Pop);
    ASSERT_TRUE(book.store(mine, first));
    EXPECT_EQ(book.find(mine).value(), first);
    ASSERT_TRUE(book.store(mine, second));
    EXPECT_EQ(book.find(mine).value(), second);
    EXPECT_FALSE(book.find(slot(dsp::test::kFirstSlot)));
}

/// A cleared slot is unknown again; clearing an empty one is no error.
// uses-cert: stamp GOLD 66FA-CAA0-25BE-B483
TEST(PresetBook, ClearsASlot)
{
    dsp::PresetBook book;
    const auto mine = slot(dsp::test::kFirstSlot);
    ASSERT_TRUE(book.store(mine,
                           named(dsp::test::kMyName, FactoryPreset::Bass)));
    ASSERT_TRUE(book.clear(mine));
    EXPECT_EQ(book.find(mine).error(), PresetError::UnknownPreset);
    EXPECT_TRUE(book.clear(mine));
}

/// The factory presets cannot be written over or cleared.
// uses-cert: stamp GOLD FBF6-861D-031E-7C8F
TEST(PresetBook, FactoryPresetsAreReadOnly)
{
    dsp::PresetBook book;
    const auto mine = named(dsp::test::kMyName, FactoryPreset::Bass);
    EXPECT_EQ(book.store(FactoryPreset::Neutral, mine).error(),
              PresetError::ReadOnlyPreset);
    EXPECT_EQ(book.clear(FactoryPreset::Neutral).error(),
              PresetError::ReadOnlyPreset);
    EXPECT_EQ(book.find(FactoryPreset::Neutral).value(),
              dsp::factoryPreset(FactoryPreset::Neutral));
}
