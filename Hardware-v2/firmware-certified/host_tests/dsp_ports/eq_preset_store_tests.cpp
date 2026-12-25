// uses-cert: stamp-file GOLD F5D0-95D5-E6D1-0E42
/// @file
/// Host tests of the presets the user saves.

#include <gtest/gtest.h>

#include "dsp/preset_record.hpp"
#include "dsp_core/record_test_preset.hpp"
#include "dsp_core/record_test_support.hpp"
#include "dsp_ports/eq_preset_store.hpp"
#include "services/fake_key_value_store.hpp"
#include "sound_store_test_constants.hpp"

namespace {

using namespace sound_store_test;
using dsp::PresetError;
using dsp_ports::SlotError;
using dsp_ports::StoredCondition;
using record_test::testPreset;
using svc::StoreKey;
using Slot = dsp::UserPresetSlot;

/// The store of the presets over the fake.
// uses-cert: stamp GOLD 03AD-CEBC-D603-BCBD
class EqPresetStoreTest : public ::testing::Test {
protected:
    station_test::FakeKeyValueStore flash_;
    dsp_ports::EqPresetStore store_{flash_};
    const Slot first_ = *Slot::make(kPresetSlot);
    const Slot last_ = *Slot::make(kOtherPresetSlot);
    const Slot empty_ = *Slot::make(kEmptyPresetSlot);
};

}  // namespace

// uses-cert: stamp GOLD D79C-94C9-0E48-2350
TEST_F(EqPresetStoreTest, ASavedPresetIsWrittenAtOnceUnderItsKey)
{
    ASSERT_TRUE(store_.save(last_, testPreset()).has_value());

    EXPECT_EQ(flash_.state().values[StoreKey::EqPreset9],
              dsp::PresetRecord::encode(testPreset()));
    EXPECT_EQ(store_.load(last_).value(), testPreset());
    EXPECT_EQ(store_.condition(last_), StoredCondition::Saved);
}

// uses-cert: stamp GOLD 3B50-C382-A784-F960
TEST_F(EqPresetStoreTest, AClearedSlotIsEmpty)
{
    ASSERT_TRUE(store_.save(first_, testPreset()).has_value());

    ASSERT_TRUE(store_.clear(first_).has_value());

    EXPECT_FALSE(store_.load(first_).value().has_value());
}

// uses-cert: stamp GOLD 303A-A501-7304-1093
TEST_F(EqPresetStoreTest, ANewerRecordIsNeverWrittenOver)
{
    flash_.state().values[StoreKey::EqPreset0] = record_test::resealed(
        dsp::PresetRecord::encode(testPreset()),
        dsp::kRecordVersionOffset, record_test::kNewerVersion);

    EXPECT_EQ(store_.save(first_, testPreset()).error(),
              SlotError::NewerVersion);
    EXPECT_EQ(flash_.state().writes, 0U);
}

// uses-cert: stamp GOLD F146-E00D-985D-C7A1
TEST_F(EqPresetStoreTest, LoadingAllFillsTheBookWithTheSavedSlots)
{
    const auto other = testPreset(record_test::kLongName);
    ASSERT_TRUE(store_.save(first_, testPreset()).has_value());
    ASSERT_TRUE(store_.save(last_, other).has_value());

    const dsp::PresetBook book = store_.loadAll();

    EXPECT_EQ(book.find(first_).value(), testPreset());
    EXPECT_EQ(book.find(last_).value(), other);
    EXPECT_EQ(book.find(empty_).error(), PresetError::UnknownPreset);
    EXPECT_EQ(store_.condition(empty_), StoredCondition::Empty);
}

// uses-cert: stamp GOLD 06EF-8E13-70CE-B1DE
TEST_F(EqPresetStoreTest, ACorruptSlotStaysEmptyInTheBook)
{
    flash_.state().values[StoreKey::EqPreset0] = record_test::truncated(
        dsp::PresetRecord::encode(testPreset()));

    const dsp::PresetBook book = store_.loadAll();

    EXPECT_EQ(book.find(first_).error(), PresetError::UnknownPreset);
    EXPECT_EQ(store_.condition(first_), StoredCondition::Corrupt);
}

// uses-cert: stamp GOLD EC9E-4933-4544-CCA6
TEST_F(EqPresetStoreTest, TheSlotsAreBoundedByTheirType)
{
    EXPECT_FALSE(Slot::make(kPresetSlotAbove).has_value());
}
